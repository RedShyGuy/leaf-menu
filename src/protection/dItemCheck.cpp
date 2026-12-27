#include "protection/dItemCheck.h"

namespace itemcheck {
namespace {
u16 GetId(const SvFgNameData& item)
{
    const u16 id = item.id & SvFgName::ID_MASK;
    return id >= SvFgName::ID_PRESENT_FIRST && id <= SvFgName::ID_PRESENT_MAX ? id - SvFgName::ID_PRESENT_OFFSET : id;
}

bool IsEmpty(const SvFgNameData& item)
{
    return (item.id & SvFgName::ID_MASK) == SvFgName::ID_EMPTY;
}

// what only the game itself puts somewhere: signs of shops, dummies, things on walls
bool IsKindPlaceable(const SvFgName& item, item::Kind kind)
{
    switch (static_cast<u32>(kind)) {
    case 0:
    case item::KIND_CLEAR_FTR:
    case item::KIND_MUSIC_WALL:
    case item::KIND_SOLD_OUT:
    case item::KIND_PICTURE_WALL:
    case item::KIND_FAKE_PICTURE_WALL:
    case item::KIND_CARDBOARD:
    case item::KIND_SOLD_OUT_RECYCLE:
    case item::KIND_DUMMY_LOCKER:
    case item::KIND_CAN_SIT_CHAIR_IN_ALL_STAGE:
    case item::KIND_SOLD_OUT_WALL:
    case item::KIND_SOLD_OUT_TSUNEKICHI:
    case item::KIND_DUMMY_WALL_2:
    case item::KIND_DUMMY_FTR_2:
    case item::KIND_MANNEQUIN_GRACE:
    case item::KIND_TOPS_WALL:
    case item::KIND_ONE_PIECE_WALL:
    case item::KIND_END:
        return false;
    case item::KIND_MY_DESIGN_OBJECT:
        return static_cast<u32>(item::GetIndex(item)) < item::MY_DESIGN_OBJECT_NUM;
    default:
        return true;
    }
}
} // namespace

bool IsKnown(const SvFgNameData& item)
{
    return IsEmpty(item) || SvFgName(GetId(item)).GetKind() != item::KIND_END;
}

bool IsPlaceable(const SvFgNameData& item, bool isOutdoors)
{
    if (IsEmpty(item)) {
        return true;
    }
    if ((item.id & SvFgName::ID_MASK) <= SvFgName::ID_FIELD_OBJECT_MAX) {
        return isOutdoors;
    }
    const SvFgName name(GetId(item));
    return IsKindPlaceable(name, name.GetKind());
}

bool IsSlot(const SvFgNameData& item)
{
    const u16 id = item.id & SvFgName::ID_MASK;
    return id >= SvFgName::ID_SLOT_FIRST && id <= SvFgName::ID_SLOT_MAX;
}

void Remove(SvFgNameData* item)
{
    item->id = SvFgName::ID_EMPTY;
    item->flags = 0;
}

void Clean(SvFgNameData* items, u32 num, bool canHaveSlots)
{
    for (u32 i = 0; i < num; i++) {
        if (!IsKnown(items[i]) && !(canHaveSlots && IsSlot(items[i]))) {
            Remove(&items[i]);
        }
    }
}

void CleanField(SvFgNameData* items, u32 num)
{
    for (u32 i = 0; i < num; i++) {
        if (!IsPlaceable(items[i], true) && !IsSlot(items[i])) {
            Remove(&items[i]);
        }
    }
}
} // namespace itemcheck
