#include "items/dItemGround.h"

#include "Ac/dAcPlayer.h"
#include "Bs/dBsNpcMgr.h"
#include "Player/dPlayerApi.h"
#include "Sv/dSvFgName.h"
#include "Sv/dSvFgNameId.h"
#include "common/dSettings.h"
#include "field/dFdInfo.h"
#include "field/dField.h"
#include "leaf/dHook.h"
#include "netgame/netgame_Api.h"
#include "stage/stage_Api.h"

LEAF_HOOK(FindPlaceableUnit, bool (*)(s32& x, s32& z, u8& layer, fgobj::FindUnitForPlayerCheck check, bool isInFront));

namespace itemground {
namespace {
// the steps to the next unit in the eight directions of the player, from the front of the screen on
const s32 STEPS_X[] = {0, 1, 1, 1, 0, -1, -1, -1};
const s32 STEPS_Z[] = {1, 1, 0, -1, -1, -1, 0, 1};
const u32 DIRECTION_NUM = 8;
// from the front to both sides and to the back
const u32 TURNS[DIRECTION_NUM] = {0, 1, 7, 2, 6, 3, 5, 4};
const u32 DIRECTION_SHIFT = 13; // (a full turn is 0x10000)
const u32 DIRECTION_HALF = 1 << (DIRECTION_SHIFT - 1);

bool IsAnywhere()
{
    return g_Settings.isPlacedAnywhere && stage::IsKind(stage::KIND_OUTDOOR, stage::GetCurrent());
}

bool IsBuilding(s32 x, s32 z)
{
    return FdInfo::IsAttribute02_03_04_A2_A5_F8(x, z, FIELD_NAME_CURRENT);
}

bool IsOtherPlayerAt(s32 x, s32 z)
{
    for (s32 i = 0; i < netgame::PLAYER_NO_MAX; i++) {
        const netgame::PlayerNo player = static_cast<netgame::PlayerNo>(i);
        long playerX;
        long playerZ;
        if (player != netgame::GetMyPlayerNo() && PlayerGetPosition(playerX, playerZ, player, false) && playerX == x &&
            playerZ == z) {
            return true;
        }
    }
    return false;
}

bool IsSomebodyAt(s32 x, s32 z)
{
    return IsOtherPlayerAt(x, z) || (BsNpcMgr::s_pInstance != NULL && BsNpcMgr::s_pInstance->IsActorUnit(x, z));
}

bool IsFree(s32 x, s32 z)
{
    const Field* field = FdInfo::GetCurrentField();
    const SvFgName* fg = field != NULL ? field->GetFg(x, z, 0) : NULL;
    return fg != NULL && (fg->id & SvFgName::ID_MASK) == SvFgName::ID_EMPTY &&
           fgobj::GetUnitLockHandle(x, z, stage::GetCurrent()) == -1 && !IsSomebodyAt(x, z);
}

// whether the player finds again what is put there by hand
bool IsInSight(s32 x, s32 z, s32 playerX, s32 playerZ)
{
    // (in a building only while the player walks over it)
    return !IsBuilding(x, z) || IsBuilding(playerX, playerZ);
}

bool OnFindPlaceableUnit(s32& x, s32& z, u8& layer, fgobj::FindUnitForPlayerCheck check, bool isInFront)
{
    // (the street is not saved: what comes out of the pockets there would be lost)
    if (!IsAnywhere() || stage::IsKind(stage::KIND_DOWNTOWN, stage::GetCurrent())) {
        return fgobj::FindPlaceableUnitAroundPlayer(x, z, layer, check, isInFront);
    }
    layer = 0;
    return FindUnit(&x, &z, check, isInFront, false);
}

leaf::Message KeepItems()
{
    g_Settings.areItemsKept = 1;
    return NULL;
}
} // namespace

fgobj::FindUnitForPlayerCheck GetCheck(const SvFgName& item)
{
    return item.id == item::ID_PATTERN                ? fgobj::FIND_UNIT_FOR_PLAYER_CHECK_DISPLAY
           : item.id <= SvFgName::ID_FIELD_OBJECT_MAX ? fgobj::FIND_UNIT_FOR_PLAYER_CHECK_PLANT
                                                      : fgobj::FIND_UNIT_FOR_PLAYER_CHECK_PUT;
}

bool CanPlace(s32 x, s32 z, fgobj::FindUnitForPlayerCheck check)
{
    return IsAnywhere() ? IsFree(x, z) : fgobj::IsPlaceableUnit(x, z, stage::NAME_NONE, check, true);
}

// (all that fgobj::IsPlaceableUnit tests beside what lies there)
bool CanReplace(s32 x, s32 z, fgobj::FindUnitForPlayerCheck check)
{
    if (IsSomebodyAt(x, z)) {
        return false;
    }
    if (IsAnywhere()) {
        return true;
    }
    if (IsBuilding(x, z)) {
        return false;
    }
    switch (check) {
    case fgobj::FIND_UNIT_FOR_PLAYER_CHECK_PUT:
        return HasAttributeFlag02At(x, z, FIELD_NAME_CURRENT);
    case fgobj::FIND_UNIT_FOR_PLAYER_CHECK_PLANT:
        return GetAttribute95EA3DAt(x, z, FIELD_NAME_CURRENT) != 0;
    case fgobj::FIND_UNIT_FOR_PLAYER_CHECK_DISPLAY:
        return HasAttributeFlag04At(x, z, FIELD_NAME_CURRENT);
    }
    return false;
}

bool FindUnit(s32* x, s32* z, fgobj::FindUnitForPlayerCheck check, bool isInFront, bool isBeside)
{
    const AcPlayer* player = PlayerGetActor(netgame::PLAYER_NO_MY_NO, false);
    long playerX;
    long playerZ;
    if (player == NULL || !PlayerGetPosition(playerX, playerZ, netgame::PLAYER_NO_MY_NO, true)) {
        return false;
    }
    const bool isAnywhere = IsAnywhere();
    const bool isOwnUnitFree = !isBeside && CanPlace(playerX, playerZ, check);
    if (isOwnUnitFree && !isInFront) {
        *x = playerX;
        *z = playerZ;
        return true;
    }
    const u32 front = static_cast<u16>(player->m_RotationY + DIRECTION_HALF) >> DIRECTION_SHIFT;
    const nn::math::VEC3 position(player->m_Position.x, player->m_Position.y, player->m_Position.z);
    for (u32 turn : TURNS) {
        const u32 direction = (front + turn) % DIRECTION_NUM;
        const s32 unitX = playerX + STEPS_X[direction];
        const s32 unitZ = playerZ + STEPS_Z[direction];
        if (CanPlace(unitX, unitZ, check) &&
            (isAnywhere ? IsInSight(unitX, unitZ, playerX, playerZ) : fgobj::Func614B90(unitX, unitZ, &position))) {
            *x = unitX;
            *z = unitZ;
            return true;
        }
    }
    *x = playerX;
    *z = playerZ;
    return isOwnUnitFree;
}

s32 RequestPlace(const SvFgName& item, s32 x, s32 z)
{
    const SvFgName empty(SvFgName::ID_EMPTY);
    const bool isPlant = GetCheck(item) == fgobj::FIND_UNIT_FOR_PLAYER_CHECK_PLANT;
    return fgobj::RequestPlace(isPlant ? fgobj::PLACE_TYPE_PLANT : fgobj::PLACE_TYPE_DISPLAY, empty, item, empty, x, z, 0, 0,
                               fgobj::TREE_SHAKE_TYPE_NONE, false, 0);
}

s32 Get()
{
    return g_Settings.isPlacedAnywhere;
}

leaf::Message Set(s32 value)
{
    g_Settings.isPlacedAnywhere = value != 0;
    // (the game takes away what lies at a building when the town is loaded)
    if (value != 0 && !g_Settings.areItemsKept) {
        return leaf::Question("PlaceAnywhere_Keep_Ask", "PlaceAnywhere_Keep_Yes", KeepItems);
    }
    return NULL;
}

void Initialize()
{
    *LeafHook_FindPlaceableUnit = OnFindPlaceableUnit;
}
} // namespace itemground
