#pragma once

#include "types.h"
#include "Sv/dSvFgName.h"
#include "Sv/dSvHouse.h"
#include "Sv/dSvPlayerInventory.h"
#include "time/time_Api.h"

#pragma pack(push, 1)
struct SvTownMap
{
    static const u32 ITEM_NUM = 5 * 4 * 0x100; // of the acres
    static const u32 GRASS_SIZE = 0x4000;

    /* 0x0000 */ u8 oceanSide;
    /* 0x0001 */ u8 townGrassType; // 0: triangles (winter: squares), 1: circles (stars), 2: squares (circles)
    /* 0x0002 */ u8 unk_0x2[0x56];
    /* 0x0058 */ SvFgNameData items[ITEM_NUM];
    /* 0x5058 */ u8 unk_0x5058[0x1428];
    /* 0x6480 */ u8 grass[GRASS_SIZE]; // how much is left (0 to 255), as the picture the game draws with
};
ASSERT_SIZE(SvTownMap, 0xA480);

// the map of the island (cut off, only what is used is named)
struct SvIslandMap
{
    static const u32 ITEM_NUM = 2 * 2 * 0x100;

    /* 0x0000 */ u8 unk_0x0[0x22];
    /* 0x0022 */ SvFgNameData items[ITEM_NUM];
    /* 0x1022 */ u8 unk_0x1022[8];
};
ASSERT_SIZE(SvIslandMap, 0x102A);

// a message of the bulletin board
struct SvBulletinBoardMessage
{
    /* 0x0000 */ u8 unk_0x0[0x1AC];
};
ASSERT_SIZE(SvBulletinBoardMessage, 0x1AC);

// the day state of the town
struct SvTownDayInfo
{
    /* 0x0000 */ SvTime savedTime; // the day of the last day change
    /* 0x0008 */ SvFgName townFruit;
    /* 0x000C */ u8 unk_0xC[0xE];
};
ASSERT_SIZE(SvTownDayInfo, 0x1A);

// what the shop pays for turnips in a week
struct SvTurnipPrices
{
    static const u32 PRICE_NUM = 14; // two for each day from Sunday on: before and from 12:00
    static const u32 MONDAY = 2;     // (those of Sunday are not used for buying)

    /* 0x0000 */ SvEncValue basePrice;
    /* 0x0008 */ SvEncValue prices[PRICE_NUM];
    /* 0x0078 */ u8 unk_0x78[8];
};
ASSERT_SIZE(SvTurnipPrices, 0x80);

// (cut off, only what is used is named)
struct SvTownData
{
    static const u32 HOUSE_NUM = 4;

    SvTownData() = delete;

    /* 0x0000 */ u8 unk_0x0[0x5C];
    /* 0x005C */ SvTownMap townMap;
    /* 0xA4DC */ SvPlayerHouse houses[HOUSE_NUM]; // of the players
    /* 0xED7C */ u8 unk_0xED7C[0x92];
    /* 0xEE0E */ SvTownDayInfo dayInfo;
    /* 0xEE28 */ u8 unk_0xEE28[0x8B7C];
    /* 0x179A4 */ SvTurnipPrices turnipPrices;
    /* 0x17A24 */ u8 unk_0x17A24[0x506E];
    /* 0x1CA92 */ SvIslandMap islandMap;
};
#pragma pack(pop)
static_assert(offsetof(SvTownData, dayInfo) == 0xEE0E);
static_assert(offsetof(SvTownData, turnipPrices) == 0x179A4);
static_assert(offsetof(SvTownData, islandMap) == 0x1CA92);
