#include "town/dDayChange.h"

#include <cstring>

#include "Other/dHeapInit.h"
#include "Other/dSystemTask.h"
#include "Sv/dSvDayChange.h"
#include "Sv/dSvFgName.h"
#include "Sv/dSvFgNameId.h"
#include "Sv/dSvGardenPlus.h"
#include "common/dFieldSize.h"
#include "common/dSettings.h"
#include "field/dFdInfo.h"
#include "field/dStrcMap.h"
#include "leaf/dHook.h"
#include "netgame/netgame_Api.h"
#include "sead/seadHeap.h"
#include "time/time_Api.h"

LEAF_HOOK(DayChange, void (*)(bool isWhilePlaying));
LEAF_HOOK(TownDayChange, void (*)());
LEAF_HOOK(StructureUnits, void (*)(const Vector2i* unit, u8 structure, FieldName field, bool isPlaced));

namespace daychange {
namespace {
// the acres with items
using fieldsize::ACRE_SIZE;
const u32 ACRE_UNIT_NUM = ACRE_SIZE * ACRE_SIZE;
const s32 TOWN_COLUMN_NUM = 5;
const s32 ISLAND_COLUMN_NUM = 2;

// the most stages a plant grows in one day change, however many days have passed
const s32 STAGE_MAX = 4;
const u16 FLAG_BURIED = 1 << 15;
const u16 FLAGS_COMMON = 0xC000; // (the others mean something else for every item)

// the items of a field before the day change, with the ground under them: a new building changes it
template <u32 NUM>
struct Items
{
    SvFgNameData names[NUM];
    u8 ground[NUM];
};
// the town before the day change
struct Before
{
    Items<SvTownMap::ITEM_NUM> town;
    Items<SvIslandMap::ITEM_NUM> island;
    u8 grass[SvTownMap::GRASS_SIZE];
};
SvStrc s_Structures[SvStrc::NUM];
bool s_IsRunning;

struct Unit
{
    s32 x;
    s32 z;
};

Unit GetUnit(u32 index, s32 columnNum)
{
    // (the acres around have no items)
    const s32 acre = index / ACRE_UNIT_NUM;
    const s32 unit = index % ACRE_UNIT_NUM;
    return {(acre % columnNum + 1) * ACRE_SIZE + unit % ACRE_SIZE, (acre / columnNum + 1) * ACRE_SIZE + unit / ACRE_SIZE};
}

// the own town without visitors
bool IsAloneInOwnTown()
{
    return GetGardenPlus() != NULL && !netgame::IsMultiPlayer() && netgame::GetNetgameType() == netgame::TYPE_NONE;
}

SvFgName ToItem(const SvFgNameData& data)
{
    SvFgName item(data.id);
    item.flags = data.flags;
    return item;
}

bool IsWilted(u16 id)
{
    return id >= item::ID_WILTED_TREE && id <= item::ID_WILTED_BAMBOO;
}

// --- the plants

// as the game lets a plant grow
SvFgNameData Grow(const SvFgNameData& old, s32 days)
{
    SvFgName plant = ToItem(old);
    s32 stageNum = days;
    if (plant.id == item::ID_BAMBOO_SHOOT) {
        // (the day on which it comes out of the ground is its first stage)
        plant = SvFgName(item::ID_BAMBOO_GROWING_1);
        stageNum--;
    }
    plant.GrowFruit(days, 0);
    for (s32 i = 0; i < stageNum && i < STAGE_MAX; i++) {
        const item::ParamFgEntry* entry = item::GetParamFgEntry(plant);
        if (entry == NULL || entry->next <= 0 || entry->next >= item::ParamFgEntry::NEXT_NONE) {
            break;
        }
        plant.id = entry->next;
    }
    return {plant.id, plant.flags};
}

// a plant that the game let wilt, took away or left out goes on growing
void KeepPlant(const SvFgNameData& old, SvFgNameData* now, const Unit& unit, FieldName field, s32 days)
{
    const u8 kind = ToItem(old).GetFgKind();
    const bool isShoot = old.id == item::ID_BAMBOO_SHOOT && (old.flags & FLAG_BURIED) != 0;
    const bool isYoung = isShoot || SvFgName::IsSaplingFgKind(kind);
    const bool isTree = SvFgName::IsGrownTreeFgKind(kind);
    const bool isLeftOut = now->id == old.id && now->flags == old.flags &&
                           (isYoung || isTree || kind == SvFgName::FG_KIND_BUSH) &&
                           FdInfo::IsAttribute02_03_04_A2_A5_F8(unit.x, unit.z, field);
    // (trees go away at the edge of the town)
    if ((isYoung && IsWilted(now->id)) || (isTree && now->id == SvFgName::ID_EMPTY) || isLeftOut) {
        *now = Grow(old, days);
    }
}

// the plant is a later stage of the other one
bool IsGrownFrom(u16 id, u16 first)
{
    SvFgName plant(first);
    for (s32 i = 0; i < STAGE_MAX; i++) {
        const item::ParamFgEntry* entry = item::GetParamFgEntry(plant);
        if (entry == NULL || entry->next <= 0 || entry->next >= item::ParamFgEntry::NEXT_NONE) {
            return false;
        }
        plant.id = entry->next;
        if (plant.id == id) {
            return true;
        }
    }
    return false;
}

// a young tree or bush that has grown gets its old size back (a bamboo shoot still comes out of the ground)
void KeepSize(const SvFgNameData& old, SvFgNameData* now)
{
    const bool isShoot = old.id == item::ID_BAMBOO_SHOOT && (old.flags & FLAG_BURIED) != 0;
    const u16 first = isShoot ? static_cast<u16>(item::ID_BAMBOO_GROWING_1) : old.id;
    const u8 kind = SvFgName(first).GetFgKind();
    const bool isBush = kind == SvFgName::FG_KIND_BUSH_SAPLING || kind == SvFgName::FG_KIND_BUSH;
    if (!(isBush ? g_Settings.isBushSizeKept : g_Settings.isTreeSizeKept) || !IsGrownFrom(now->id, first)) {
        return;
    }
    const u16 flags = isShoot ? 0 : old.flags;
    *now = {first, static_cast<u16>((flags & ~FLAGS_COMMON) | (now->flags & FLAGS_COMMON))};
}

// --- the items

// the game takes rocks away that lie on wrong ground
void KeepRock(const SvFgNameData& old, SvFgNameData* now)
{
    const SvFgName item = ToItem(old);
    if (now->id == SvFgName::ID_EMPTY && item.GetFgKind() == SvFgName::FG_KIND_ROCK && !item.IsEggRock()) {
        *now = {old.id, static_cast<u16>(old.flags & FLAGS_COMMON)};
    }
}

template <u32 NUM>
void Remember(Items<NUM>* items, const SvFgNameData* names, s32 columnNum, FieldName field)
{
    std::memcpy(items->names, names, sizeof(items->names));
    for (u32 i = 0; i < NUM; i++) {
        const Unit unit = GetUnit(i, columnNum);
        items->ground[i] = FdInfo::GetAttribute(unit.x, unit.z, field);
    }
}

template <u32 NUM>
void Restore(const Items<NUM>& items, SvFgNameData* names, s32 columnNum, FieldName field, s32 days)
{
    for (u32 i = 0; i < NUM; i++) {
        const SvFgNameData& old = items.names[i];
        const Unit unit = GetUnit(i, columnNum);
        if (old.id == SvFgName::ID_EMPTY || items.ground[i] != FdInfo::GetAttribute(unit.x, unit.z, field)) {
            continue;
        }
        if (g_Settings.arePlantsKept && days > 0) {
            KeepPlant(old, &names[i], unit, field, days);
        }
        KeepSize(old, &names[i]);
        if (g_Settings.areItemsKept) {
            KeepRock(old, &names[i]);
        }
    }
}

s32 GetDays(const SvTime& last, const SvTime& today)
{
    const nn::fnd::DateTimeParameters from = time::SvTimeToParameters(&last);
    const nn::fnd::DateTimeParameters to = time::SvTimeToParameters(&today);
    return time::Func2FD4D8(&to, &from, true);
}

// Before is only there during the day change: it is too large for the memory of the module. (The game can load the town in a
// thread, and the system heap has a lock for that. The game takes what it needs for its day change from the work heap.)
Before* AllocateBefore(sead::Heap** heap)
{
    sead::Heap* const heaps[] = {g_SystemTaskState.systemHeap, reinterpret_cast<sead::Heap*>(HeapInit::s_pWorkHeap)};
    for (sead::Heap* candidate : heaps) {
        void* memory = candidate != NULL ? candidate->tryAlloc(sizeof(Before), alignof(Before)) : NULL;
        if (memory != NULL) {
            *heap = candidate;
            return static_cast<Before*>(memory);
        }
    }
    return NULL;
}

// update: the function of the game that lets the days go by
template <typename Update>
void KeepTown(const Update& update)
{
    SvGardenPlus* garden = GetGardenPlus();
    const bool isNeeded = g_Settings.isGrassKept || g_Settings.areItemsKept || g_Settings.arePlantsKept ||
                          g_Settings.isTreeSizeKept || g_Settings.isBushSizeKept;
    // (a new town has no day before: the game makes its grass and its trees)
    if (!isNeeded || !IsAloneInOwnTown() || !time::SvTimeIsValid(&garden->data.townData.dayInfo.savedTime)) {
        update();
        return;
    }
    SvTownData& town = garden->data.townData;
    const SvTime last = town.dayInfo.savedTime;
    std::memcpy(s_Structures, garden->data.GetStrcData().strcs, sizeof(s_Structures));
    sead::Heap* heap = NULL;
    Before* before = AllocateBefore(&heap);
    if (before != NULL) {
        std::memcpy(before->grass, town.townMap.grass, sizeof(before->grass));
        Remember(&before->town, town.townMap.items, TOWN_COLUMN_NUM, FIELD_NAME_TOWN);
        Remember(&before->island, town.islandMap.items, ISLAND_COLUMN_NUM, FIELD_NAME_LOBBY_ISLAND);
    }

    s_IsRunning = true;
    update();
    s_IsRunning = false;

    if (before == NULL) {
        // (no memory: then this day change is the one of the game)
        return;
    }
    if (g_Settings.isGrassKept) {
        std::memcpy(town.townMap.grass, before->grass, sizeof(before->grass));
    }
    const s32 days = GetDays(last, town.dayInfo.savedTime);
    Restore(before->town, town.townMap.items, TOWN_COLUMN_NUM, FIELD_NAME_TOWN, days);
    Restore(before->island, town.islandMap.items, ISLAND_COLUMN_NUM, FIELD_NAME_LOBBY_ISLAND, days);
    heap->free(before);
}

void OnDayChange(bool isWhilePlaying)
{
    KeepTown([isWhilePlaying] { UpdateDayChange(isWhilePlaying); });
}

void OnTownDayChange()
{
    KeepTown(Func116D0C);
}

// --- the buildings

bool HasStructure(const SvStrc (&structures)[SvStrc::NUM], const Vector2i& unit, u8 structure)
{
    for (const SvStrc& other : structures) {
        if (static_cast<u8>(other.id) == structure && other.x == unit.x && other.z == unit.y) {
            return true;
        }
    }
    return false;
}

// a building that came in this day change: it needs its place
bool IsNew(const Vector2i& unit, u8 structure)
{
    return s_IsRunning && HasStructure(GetGardenPlus()->data.GetStrcData().strcs, unit, structure) &&
           !HasStructure(s_Structures, unit, structure);
}

// The game goes through all buildings when a town is loaded and takes away what lies at them, e.g. in front of a door.
// Without isPlaced it only makes the ground.
void OnStructureUnits(const Vector2i* unit, u8 structure, FieldName field, bool isPlaced)
{
    const bool isKept = g_Settings.areItemsKept && IsAloneInOwnTown() && !IsNew(*unit, structure);
    Func5282E0(unit, structure, field, isPlaced && !isKept);
}
} // namespace

void Initialize()
{
    *LeafHook_DayChange = OnDayChange;
    *LeafHook_TownDayChange = OnTownDayChange;
    *LeafHook_StructureUnits = OnStructureUnits;
}
} // namespace daychange
