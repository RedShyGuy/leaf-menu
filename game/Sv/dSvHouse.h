#pragma once

#include "types.h"
#include "Sv/dSvFgName.h"

#pragma pack(push, 1)
// the outside of a house (only what is used is named)
struct SvHouseExterior
{
    /* 0x0000 */ u8 houseSize; // 0: tent
    /* 0x0001 */ u8 unk_0x1[8];
};
ASSERT_SIZE(SvHouseExterior, 0x9);

struct SvRoom
{
    static const u32 ITEM_NUM = 100;
    static const u32 TOP_ITEM_NUM = 64;

    /* 0x0000 */ u8 unk_0x0[0x62];
    /* 0x0062 */ SvFgNameData items[ITEM_NUM];
    /* 0x01F2 */ SvFgNameData topItems[TOP_ITEM_NUM]; // on furniture
    /* 0x02F2 */ SvFgNameData wallpaper;
    /* 0x02F6 */ SvFgNameData flooring;
    /* 0x02FA */ SvFgNameData playingSong;
    /* 0x02FE */ SvFgNameData nextSong;
};
ASSERT_SIZE(SvRoom, 0x302);

enum SvRoomIndex
{
    SV_ROOM_MAIN = 0,
};

struct SvPlayerHouse
{
    static const u32 ROOM_NUM = 6;

    SvPlayerHouse() = delete;

    // the roof of exterior2 by its item
    void SetExterior2Roof(const SvFgName* item);

    /* 0x0000 */ u32 pad_0x0;
    /* 0x0004 */ SvHouseExterior exterior1; // what stands there
    /* 0x000D */ SvHouseExterior exterior2; // what is ordered: it is copied at the day change
    /* 0x0016 */ u16 pad_0x16;
    /* 0x0018 */ SvRoom rooms[ROOM_NUM]; // SvRoomIndex
    /* 0x1224 */ u8 cockroachData[4];
};
#pragma pack(pop)
ASSERT_SIZE(SvPlayerHouse, 0x1228);

// (the names in the decomp are their addresses)
// orders the next size of a room, as Tom Nook does: exterior2 and isRoomUpgrading. The first one gets the default parts.
void Func24E000(SvPlayerHouse* house, u32 room);
// the day change of the outside of a house: what was ordered stands there. Also sets the flags of the player and the town.
void Func10BA08(SvPlayerHouse* house, u32 player, s32 days);
// the day change of a room (index: SvRoomIndex): the ordered size is built
void Func10B9AC(SvRoom* room, u32 player, u32 index, s32 days);
