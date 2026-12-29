#pragma once

#include "types.h"
#include "Sv/dSvNpc.h"
#include "Sv/dSvPlayer.h"
#include "Sv/dSvStrc.h"
#include "Sv/dSvTown.h"

// The save file garden_plus.dat in memory (cut off, only what is used is named).
struct SvGardenData
{
    static const u32 SIZE = 0x71880; // of the whole data, what a host sends to a guest

    SvGardenData() = delete;

    SvNpcData& GetNpcData() { return *reinterpret_cast<SvNpcData*>(npcData); }
    SvStrcData& GetStrcData() { return *reinterpret_cast<SvStrcData*>(strcData); }

    /* 0x0000 */ u8 header[0x20];
    /* 0x0020 */ SvPlayerData players;
    /* 0x29220 */ u8 npcData[0x22BE0]; // GetNpcData (its end is not named)
    /* 0x4BE00 */ u8 strcData[0x75A4]; // GetStrcData (its size is not known here)
    /* 0x533A4 */ SvTownData townData;
};
static_assert(offsetof(SvGardenData, townData) == 0x533A4);

struct SvGardenPlus
{
    SvGardenPlus() = delete;

    /* 0x0000 */ u8 secureValue[0x80];
    /* 0x0080 */ SvGardenData data;
};
static_assert(offsetof(SvGardenPlus, data) == 0x80);

// the town in memory: on a visit it is the one of the host
SvGardenData* GetGardenData();
// NULL before the save was loaded
SvGardenPlus* GetGardenPlus();
