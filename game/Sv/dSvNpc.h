#pragma once

#include "types.h"

// a villager (only what is used is named)
struct SvNpc
{
    static const u32 INVITED = 3 << 9;

    SvNpc() = delete;

    // a player invited them on a visit
    bool IsInvited() const { return (status & INVITED) != 0; }

    /* 0x0000 */ u8 unk_0x0[0x2510];
    /* 0x2510 */ u32 status;
    /* 0x2514 */ u8 unk_0x2514[4];
};
ASSERT_SIZE(SvNpc, 0x2518);

// the villagers of the town (only what is used is named)
struct SvVillagers
{
    SvVillagers() = delete;

    // who has packed leaves the town (true: somebody left)
    bool RemoveMovingOutVillager();
    // picks somebody who wants to move away
    void Func110448();

    /* 0x0000 */ u8 unk_0x0[0x19760];
    /* 0x19760 */ s8 wishDays; // since when somebody wants to move away, or since the last move
    /* 0x19761 */ s8 unk_0x19761;
    /* 0x19762 */ s8 wishVillager; // who wants to move away (-1: nobody)
    /* 0x19763 */ u8 unk_0x19763[5];
};
ASSERT_SIZE(SvVillagers, 0x19768);

struct SvNpcData
{
    SvNpcData() = delete;

    /* 0x0000 */ u32 checksum;
    /* 0x0004 */ SvVillagers villagers;
    /* 0x1976C */ SvNpc departed[2];   // who has left this town and goes to another one
    /* 0x1E19C */ SvNpc visitArrival;  // who comes from a visit
    /* 0x206B4 */ SvNpc otherArrival;  // who comes from another town without a visit
};
static_assert(offsetof(SvNpcData, departed) == 0x1976C);
static_assert(offsetof(SvNpcData, otherArrival) == 0x206B4);

// empties a place of departed (row 0) or of the arrivals (row 1)
void ClearKeptVillager(SvNpc* departed, u32 row, u32 index);
// somebody moves in: whom the player invited, who comes from another town, with isRandom also anybody (true: somebody came)
bool Func10CB0C(SvVillagers* villagers, s32 days, bool isRandom);
