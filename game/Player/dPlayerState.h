#pragma once

#include "types.h"
#include "Sv/dSvFgName.h"

// What the other consoles know of a player. It can lie at any address, so the structures are packed.
#pragma pack(push, 1)
struct PlayerNetState
{
    static const u8 STAGE_NOT_SET = 0xFF;

    u8 stage;  // stage::Name
    u8 action; // PlayerAction
    u8 unk_0x2[0xB];
};
ASSERT_SIZE(PlayerNetState, 0xD);

// what belongs to the action
struct PlayerActionData
{
    u8 data[0x18];
};
ASSERT_SIZE(PlayerActionData, 0x18);

// the packet: both together
struct PlayerState
{
    PlayerNetState state;
    u8 unk_0xD;
    PlayerActionData action;
};
ASSERT_SIZE(PlayerState, 0x26);
#pragma pack(pop)

// (only those that are used are here)
enum PlayerAction : u8
{
    PLAYER_ACTION_SIT_BOAT = 3,
    PLAYER_ACTION_DIVE_END = 35,
    PLAYER_ACTION_DIVE_CATCH = 36,
    PLAYER_ACTION_CHANGE_OUTFIT = 54,
    PLAYER_ACTION_CHANGE_TOOL = 56,
    PLAYER_ACTION_PICK_UP_WAIT = 60,
    PLAYER_ACTION_PICK_UP_MAIN = 61,
    PLAYER_ACTION_PUT_AWAY = 62,
    PLAYER_ACTION_PUT_AWAY_FAIL = 63,
    PLAYER_ACTION_PULL_MAIN = 64,
    PLAYER_ACTION_PICK_UP_SHOW_OFF = 65,
    PLAYER_ACTION_PICK_UP_SHOW_OFF_2 = 66,
    PLAYER_ACTION_DIG_HOLE = 79,
    PLAYER_ACTION_DIG_OUT_ITEM = 80,
    PLAYER_ACTION_AXE_WAIT = 86,
    PLAYER_ACTION_AXE_BOUNCE = 88,
    PLAYER_ACTION_AXE_HIT = 90,
    PLAYER_ACTION_BEGIN_FALL_IN_HOLE = 94,
    PLAYER_ACTION_EXIT_HOLE = 97,
    PLAYER_ACTION_NET_CATCH = 113,
    PLAYER_ACTION_NET_CATCH_PUTAWAY = 114,
    PLAYER_ACTION_THROW_INSECTFISH = 115,
    PLAYER_ACTION_TRANSACTION_PASS = 116,
    PLAYER_ACTION_FIRE_SETOFF = 142,
    PLAYER_ACTION_MENU_SHOW_OFF = 146,
    PLAYER_ACTION_EAT_ITEM = 147,
    PLAYER_ACTION_EAT_EVENT_ITEM = 148,
    PLAYER_ACTION_ROD_CATCH = 180,
    PLAYER_ACTION_ROD_CATCH_FALL = 181,
    PLAYER_ACTION_ROD_CAUGHT = 183,
    PLAYER_ACTION_BARBER_CHANGE_APPEARANCE = 185,
    PLAYER_ACTION_BARBER_RESTORE_OUTFIT = 186,
    PLAYER_ACTION_BOAT_SIT_PREPARE = 187,
    PLAYER_ACTION_BOAT_SIT_DOWN = 188,
    PLAYER_ACTION_BOAT_GET_UP = 191,
    PLAYER_ACTION_HALLOWEEN_CHANGE = 192,

    PLAYER_ACTION_NUM = 235,
};

// the seats of Kapp'n's boat (the first byte of the data of PLAYER_ACTION_BOAT_SIT_DOWN)
const u32 BOAT_SEAT_NUM = 4;
