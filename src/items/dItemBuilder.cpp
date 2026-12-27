#include "items/dItemBuilder.h"

#include "Player/dPlayerApi.h"
#include "Sv/dSvFgName.h"
#include "Sv/dSvFgNameId.h"
#include "common/dFieldSquare.h"
#include "fgobj/dObjectExe.h"
#include "fgobj/fgobj_Api.h"
#include "field/dFdInfo.h"
#include "field/dField.h"
#include "items/dItemGround.h"
#include "items/dItemObject.h"
#include "items/dItemPreview.h"
#include "netgame/dPacketQueue.h"
#include "netgame/netgame_Api.h"
#include "protection/dItemCheck.h"
#include "stage/stage_Api.h"

namespace itembuilder {
namespace {
using namespace fieldsquare;
static_assert(leaf::CatalogBuilder::SIZE_LARGEST * leaf::CatalogBuilder::SIZE_LARGEST == itempreview::UNIT_NUM,
              "a wrong number of units");

// a change that waits: for a request, or for the unit when something else is still going on there
struct Change
{
    Unit unit;
    SvFgNameData old;  // what goes away (ID_EMPTY: the unit is free)
    SvFgNameData item; // what comes there (ID_EMPTY: nothing)
    u8 failNum;        // how often the host has refused it
};
const SvFgNameData EMPTY = {SvFgName::ID_EMPTY, 0};

const u32 CHANGE_MAX = 256;
Change s_Changes[CHANGE_MAX];
u32 s_ChangeNum;
stage::Name s_ChangeStage;

// the requests that are on their way (fgobj has 4 for everything)
using itemground::HANDLE_NONE;
const u32 REQUEST_NUM = 4;
struct Request
{
    s32 handle;
    Change change;
};
Request s_Requests[REQUEST_NUM] = {{HANDLE_NONE, {}}, {HANDLE_NONE, {}}, {HANDLE_NONE, {}}, {HANDLE_NONE, {}}};
const u8 FAIL_MAX = 3;
// half of the table stays free for what the players do meanwhile (fgobj::s_PlaceActions)
const u32 ACTION_MAX = fgobj::PLACE_ACTION_NUM / 2;

const SvFgName* GetFg(const Unit& unit)
{
    const Field* field = FdInfo::GetCurrentField();
    return field != NULL ? field->GetFg(unit.x, unit.z, 0) : NULL;
}

// the player would stand in it (the game only looks at the other players)
bool IsPlayerInside(const SvFgName& item, const Unit& unit)
{
    Unit player;
    return itemground::GetCheck(item) == fgobj::FIND_UNIT_FOR_PLAYER_CHECK_PLANT && !itemobject::IsPassable(item.id) &&
           GetPlayerUnit(&player) && IsSame(player, unit);
}

bool CanPlace(const SvFgName& item, const Unit& unit)
{
    return item.id != SvFgName::ID_EMPTY && !IsPlayerInside(item, unit) &&
           itemground::CanPlace(unit.x, unit.z, itemground::GetCheck(item));
}

// not the units of a snowman, and nothing the game does not know
bool CanRemove(const SvFgName* fg)
{
    if (fg == NULL) {
        return false;
    }
    const u16 id = fg->id & SvFgName::ID_MASK;
    const SvFgNameData data = {fg->id, fg->flags};
    return id <= SvFgName::ID_FIELD_OBJECT_MAX || (id < SvFgName::ID_SLOT_FIRST && itemcheck::IsKnown(data));
}

// something else is still going on there
bool IsBusy(const Unit& unit)
{
    const stage::Name stage = stage::GetCurrent();
    return fgobj::GetUnitLockHandle(unit.x, unit.z, stage) != -1 || fgobj::FindPlaceAction(unit.x, unit.z, stage) != -1;
}

// Whether the item can be there once the unit is empty. What is there now must not go away for nothing.
bool CanReplace(const SvFgName& item, const Unit& unit)
{
    const SvFgName* fg = GetFg(unit);
    return item.id != SvFgName::ID_EMPTY && CanRemove(fg) && (fg->id != item.id || fg->flags != item.flags) &&
           !IsPlayerInside(item, unit) && itemground::CanReplace(unit.x, unit.z, itemground::GetCheck(item));
}

// false: too many wait
bool AddChange(const Unit& unit, const SvFgNameData& old, const SvFgNameData& item, u8 failNum)
{
    u32 index = 0;
    while (index < s_ChangeNum && !IsSame(s_Changes[index].unit, unit)) {
        index++;
    }
    if (index == CHANGE_MAX) {
        return false;
    }
    if (index == s_ChangeNum) {
        s_ChangeNum++;
    }
    s_Changes[index] = {unit, old, item, failNum};
    s_ChangeStage = stage::GetCurrent();
    return true;
}

void EraseChange(u32 index)
{
    s_ChangeNum--;
    for (u32 i = index; i < s_ChangeNum; i++) {
        s_Changes[i] = s_Changes[i + 1];
    }
}

// a change that has not begun yet (false: there is none)
bool CancelChange(const Unit& unit)
{
    for (u32 i = 0; i < s_ChangeNum; i++) {
        if (IsSame(s_Changes[i].unit, unit)) {
            EraseChange(i);
            return true;
        }
    }
    return false;
}

u32 GetActionNum()
{
    u32 num = 0;
    for (const fgobj::PlaceAction& action : fgobj::s_PlaceActions) {
        num += action.state != 0 ? 1 : 0;
    }
    return num;
}

void AddRequest(s32 handle, const Change& change)
{
    for (Request& request : s_Requests) {
        if (request.handle == HANDLE_NONE) {
            request = {handle, change};
            return;
        }
    }
}

bool IsWaiting(const Unit& unit)
{
    for (u32 i = 0; i < s_ChangeNum; i++) {
        if (IsSame(s_Changes[i].unit, unit)) {
            return true;
        }
    }
    return false;
}

// a request is over (as a guest the host can refuse it: what was there may not be gone yet for the host)
void EndRequest(Request& request, fgobj::PlaceRequestState state)
{
    const Change& change = request.change;
    if (state == fgobj::PLACE_REQUEST_STATE_FAIL && change.failNum < FAIL_MAX && IsHere() &&
        stage::GetCurrent() == s_ChangeStage && !IsWaiting(change.unit)) {
        AddChange(change.unit, EMPTY, change.item, change.failNum + 1);
    }
    request.handle = HANDLE_NONE;
}

// The unit is empty at once, for all players, as when a flower is trampled: that needs no request and no player who digs.
// false: something else is still going on there
bool TryRemove(const Change& change)
{
    const Unit& unit = change.unit;
    const stage::Name stage = stage::GetCurrent();
    const SvFgName* fg = GetFg(unit);
    // (it can be another one than when the change was made)
    if (!CanRemove(fg) || fg->id != change.old.id) {
        return true;
    }
    if (IsBusy(unit)) {
        return false;
    }
    if (netgame::IsMultiplePlayer()) {
        const netgame::TramplePacket packet = {
            {fg->id, fg->flags}, stage, static_cast<u8>(unit.x), static_cast<u8>(unit.z), 0};
        netgame::EnqueuePacket(netgame::PACKET_TRAMPLE, netgame::PLAYER_NO_TARGET_ALL, &packet, sizeof(packet));
    }
    ReplaceFieldItem(unit.x, unit.z, 0, stage, SvFgName(SvFgName::ID_EMPTY));
    fgobj::RefreshUnit(unit.x, unit.z, true);
    return true;
}

// false: there is no request free
bool TryPlace(Change& change, s32* handle)
{
    SvFgName item(change.item.id);
    item.flags = change.item.flags;
    const Unit& unit = change.unit;
    if (change.old.id != SvFgName::ID_EMPTY) {
        if (!CanReplace(item, unit) || !TryRemove(change)) {
            return true;
        }
        change.old = EMPTY;
    }
    // (another player can have been faster)
    if (!CanPlace(item, unit)) {
        return true;
    }
    *handle = itemground::RequestPlace(item, unit.x, unit.z);
    return *handle != HANDLE_NONE;
}

leaf::Message Check()
{
    return IsHere() ? leaf::Message(NULL) : leaf::Warning("Items_Outdoor_Text");
}

// the thing itself where it can be put, a tile where something is or the ground is not right
void ShowSquare(const SvFgName& item, s32 size, bool isReplacing)
{
    Unit freeUnits[itempreview::UNIT_NUM];
    Unit otherUnits[itempreview::UNIT_NUM];
    s32 freeNum = 0;
    s32 otherNum = 0;
    for (s32 i = 0; i < size * size; i++) {
        const Unit unit = GetUnit(i, size);
        if (CanPlace(item, unit) || (isReplacing && CanReplace(item, unit))) {
            freeUnits[freeNum++] = unit;
        } else if (GetFg(unit) != NULL) {
            otherUnits[otherNum++] = unit;
        }
    }
    itempreview::Show(item, freeUnits, freeNum);
    itempreview::ShowTiles(otherUnits, otherNum);
}

void UpdateSquare(u16 number, s32 size, bool isReplacing)
{
    // (the place can end while the window is still there)
    if (!IsHere()) {
        return;
    }
    UpdateCamera();
    fgobj::SetUnk94FE5C();
    ShowSquare(itemobject::MakeItem(number), size, isReplacing);
}

bool Place(u16 number, s32 size, bool isReplacing)
{
    const SvFgName item = itemobject::MakeItem(number);
    const SvFgNameData data = {item.id, item.flags};
    bool isChanged = false;
    for (s32 i = 0; IsHere() && i < size * size; i++) {
        const Unit unit = GetUnit(i, size);
        if (CanPlace(item, unit)) {
            isChanged = AddChange(unit, EMPTY, data, 0) || isChanged;
        } else if (isReplacing && CanReplace(item, unit)) {
            const SvFgName* fg = GetFg(unit);
            isChanged = AddChange(unit, {fg->id, fg->flags}, data, 0) || isChanged;
        }
    }
    return isChanged;
}

bool Remove(s32 size)
{
    bool isChanged = false;
    for (s32 i = 0; IsHere() && i < size * size; i++) {
        const Unit unit = GetUnit(i, size);
        const SvFgName* fg = GetFg(unit);
        isChanged = CancelChange(unit) || isChanged;
        isChanged = (CanRemove(fg) && AddChange(unit, {fg->id, fg->flags}, EMPTY, 0)) || isChanged;
    }
    return isChanged;
}

u16 Copy()
{
    const SvFgName* fg = GetFg(GetCenter());
    return fg != NULL ? itemobject::GetNumber(*fg) : leaf::CATALOG_GAP;
}
} // namespace

constexpr leaf::CatalogBuilder BUILDER = {
    Check, fieldsquare::Begin, fieldsquare::End, UpdateSquare, fieldsquare::Move, Place, Remove, Copy,
};

void Update()
{
    u32 requestNum = 0;
    for (Request& request : s_Requests) {
        if (request.handle == HANDLE_NONE) {
            continue;
        }
        const fgobj::PlaceRequestState state = fgobj::GetPlaceRequestState(request.handle);
        if (state != fgobj::PLACE_REQUEST_STATE_IN_PROGRESS) {
            EndRequest(request, state);
        } else {
            requestNum++;
        }
    }
    if (s_ChangeNum == 0) {
        return;
    }
    if (!IsHere() || stage::GetCurrent() != s_ChangeStage) {
        s_ChangeNum = 0;
        return;
    }
    u32 index = 0;
    while (index < s_ChangeNum) {
        Change& change = s_Changes[index];
        const bool isReplacement = change.old.id != SvFgName::ID_EMPTY;
        bool isDone = false;
        if (change.item.id == SvFgName::ID_EMPTY) {
            isDone = TryRemove(change);
        } else if (isReplacement && IsBusy(change.unit)) {
            // (what is there stays until it can go away and the new thing can come at once)
        } else if (requestNum < REQUEST_NUM && GetActionNum() + requestNum < ACTION_MAX) {
            // (it needs its request first and then a place in the table)
            s32 handle = HANDLE_NONE;
            isDone = TryPlace(change, &handle);
            if (handle != HANDLE_NONE) {
                AddRequest(handle, change);
                requestNum++;
            } else if (!isDone) {
                requestNum = REQUEST_NUM;
            }
        }
        if (isDone) {
            EraseChange(index);
        } else {
            index++;
        }
    }
}
} // namespace itembuilder
