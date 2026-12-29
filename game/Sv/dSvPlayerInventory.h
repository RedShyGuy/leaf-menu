#pragma once

#include "types.h"
#include "Sv/dSvFgName.h"

// the pockets of a player
struct SvPlayerInventory
{
    static const u32 SIZE = 16;
    static const u8 APPEARANCE_NORMAL = 0; // (the others: wrapped or as a letter)

    SvPlayerInventory() = delete;

    // the first slot that is empty (-1: none)
    s32 FindEmptySlot() const;

    /* 0x0000 */ SvFgName items[SIZE];
    /* 0x0040 */ u8 appearances[SIZE];
};
ASSERT_SIZE(SvPlayerInventory, 0x50);

// a number that is not saved as it is (bells ...)
struct SvEncValue
{
    SvEncValue() = delete;

    void Set(u32 value);
    u32 Get() const;

    /* 0x0000 */ u8 data[8];
};
ASSERT_SIZE(SvEncValue, 0x8);

// puts the item into the first empty slot (false: there is none). isUnlocked: the player knows it now (catalog)
bool Func2BFDE0(SvPlayerInventory* inventory, const SvFgName* item, u32 appearance, u32 isUnlocked);
// puts the item into the slot
bool Func2BFF98(SvPlayerInventory* inventory, u32 slot, const SvFgName* item, u32 appearance, u32 isUnlocked);
// sets the bells in the wallet of the player with these pockets, at most 99,999. Returns how many are too many.
s32 Func2C0284(SvPlayerInventory* inventory, u32 bells);
