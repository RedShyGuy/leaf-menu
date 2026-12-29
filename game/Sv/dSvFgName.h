#pragma once

#include "types.h"

namespace item {
enum Kind
{
    KIND_CLEAR_FTR = 1,
    KIND_MONEY = 2,
    KIND_PAPER = 41,
    KIND_MUSIC_WALL = 49,
    KIND_FRUIT = 51,
    KIND_PERFECT_FRUIT = 52,
    KIND_TURNIPS = 57,
    KIND_SOLD_OUT = 59,
    KIND_SHELL = 60,
    KIND_MY_DESIGN_OBJECT = 72,
    KIND_PICTURE_WALL = 86,
    KIND_FAKE_PICTURE_WALL = 87,
    KIND_FRUIT_BASKET = 117,
    KIND_PERFECT_FRUIT_BASKET = 118,
    KIND_CARDBOARD = 119,
    KIND_SOLD_OUT_RECYCLE = 124,
    KIND_DUMMY_LOCKER = 126,
    KIND_CAN_SIT_CHAIR_IN_ALL_STAGE = 127,
    KIND_SOLD_OUT_WALL = 133,
    KIND_SOLD_OUT_TSUNEKICHI = 139,
    KIND_DUMMY_WALL_2 = 140,
    KIND_DUMMY_FTR_2 = 143,
    KIND_MANNEQUIN_GRACE = 145,
    KIND_TOPS_WALL = 147,
    KIND_ONE_PIECE_WALL = 148,
    KIND_END = 155,
};
const u32 MY_DESIGN_OBJECT_NUM = 13;
} // namespace item

// the plain data of an item, for places where it can lie at any address
struct __attribute__((packed)) SvFgNameData
{
    u16 id;
    u16 flags;
};
ASSERT_SIZE(SvFgNameData, 0x4);

// an item: its ID and flags
class SvFgName
{
public:
    enum Id : u16
    {
        ID_FIELD_OBJECT_MAX = 0xFD, // trees, flowers, holes ...: only outdoors
        ID_PRESENT_FIRST = 0x4000,  // the item of the ID without ID_PRESENT_OFFSET, wrapped
        ID_PRESENT_MAX = 0x5FFF,
        ID_PRESENT_OFFSET = 0x2000,
        ID_SLOT_FIRST = 0x7FF8, // units that belong to a snowman or to larger furniture
        ID_SLOT_MAX = 0x7FFC,
        ID_EMPTY = 0x7FFE,
        ID_MASK = 0x7FFF,
    };
    // the flags of a grown apple, orange, pear, peach or cherry tree. (its fruit is ripe while the lowest three are 0)
    enum TreeFlags : u16
    {
        TREE_FLAG_PERFECT = 1 << 3,       // all its fruit is perfect
        TREE_FLAG_PERFECT_FRUIT = 1 << 7, // the first of the three (the next bits: the second and the third)
    };

    SvFgName() = delete; // (its constructor is not used here)
    explicit SvFgName(u16 id) : id(id), flags(0) {}
    // (not trivial, as in the game: a function returns an item through a pointer)
    SvFgName(const SvFgName& other) : id(other.id), flags(other.flags) {}
    SvFgName& operator=(const SvFgName& other)
    {
        id = other.id;
        flags = other.flags;
        return *this;
    }

    // the item of a kind (item::Kind) by its index in it
    static SvFgName MakeOfKind(u8 kind, u32 index);
    // KIND_END: the game does not know the item
    item::Kind GetKind() const;
    // what lies in the pocket after picking: another item for the flowers of the field, empty for the other objects there
    SvFgName GetPickedItem() const;
    // the texture of the item in Layout/ItemWin/item_icon_tex.arc, without .bclim
    const char* GetIconName() const;

    // the kind of a field object
    enum FgKind : u8
    {
        FG_KIND_ROCK = 10,
        FG_KIND_WILTED_FLOWER = 19,
        FG_KIND_BUSH_SAPLING = 22,
        FG_KIND_BUSH = 23,
    };
    u8 GetFgKind() const;
    // a tree, cedar, palm, bush or bamboo of the first stage
    static bool IsSaplingFgKind(u8 fgKind);
    // a tree, cedar, palm or bamboo from the second stage on
    static bool IsGrownTreeFgKind(u8 fgKind);
    // (the wilted ones have a kind of their own)
    static bool IsFlowerFgKind(u8 fgKind);
    // a rock of Bunny Day
    bool IsEggRock() const;
    // the fruit of a tree grows (other items stay as they are). manure: 0 to 2 pieces beside it
    void GrowFruit(u32 days, u32 manure);

    // how many pieces a basket of fruit / a stack of paper has (0: it is none)
    u32 Func76C9CC() const;
    u32 Func76C290() const;
    bool SetMtFruitCount(u32 count); // 2 to 9
    bool SetPaperCount(u32 count);   // 1 to 4

    u16 id;    // 0x0
    u16 flags; // 0x2
};
ASSERT_SIZE(SvFgName, 0x4);

// the basket of a fruit / the fruit of a basket (ID_EMPTY: there is none)
u16 Func76B5AC(SvFgName item);
u16 Func76A3EC(SvFgName item);

namespace item {
// the index of an item in its kind (-1: none)
s32 GetIndex(const SvFgName& item);

// what the game knows of a field object (only what is used is named)
struct ParamFgEntry
{
    static const s16 NEXT_NONE = 254; // (and above, or 0)

    /* 0x0 */ u8 unk_0x0[6];
    /* 0x6 */ s16 next; // what grows of it in a day
    /* 0x8 */ u8 unk_0x8[8];
};
ASSERT_SIZE(ParamFgEntry, 0x10);
// NULL: it is no field object
const ParamFgEntry* GetParamFgEntry(const SvFgName& item);
} // namespace item
