#pragma once

#include "nn/math/math_Vector3.h"
#include "stage/stage_Api.h"
#include "types.h"

class SvFgName;

// the objects of a field: what lies and grows there
namespace fgobj {
// a change of a unit that is being shown (only what is used is named)
struct PlaceAction
{
    u8 unk_0x0[0x11];
    u8 state; // 0x11 0: free
    u8 unk_0x12[4];
};
ASSERT_SIZE(PlaceAction, 0x16);

const u32 PLACE_ACTION_NUM = 32;
// The game does not test whether one is free: the 33rd change is written in front of the table.
extern PlaceAction s_PlaceActions[PLACE_ACTION_NUM];

// What is done at a unit. (Most others wait in the table for the animation of a player and stay there without it, on all
// consoles.)
enum PlaceType : u8
{
    PLACE_TYPE_PICK_UP = 0x01,
    PLACE_TYPE_PICK_UP_FULL = 0x02, // the pockets are full: the player can swap it for something
    PLACE_TYPE_PLANT = 0x0C, // any object of the field: it pops up with a bounce and a sound
    PLACE_TYPE_DISPLAY = 0x0D, // a design, or any item that can be carried: it grows where it lies
    PLACE_TYPE_DIG_ITEM = 0x14,
    PLACE_TYPE_DIG_ITEM_FULL = 0x15,
};
enum TreeShakeType : u8
{
    TREE_SHAKE_TYPE_NONE = 0,
};
enum PlaceRequestState : u8
{
    PLACE_REQUEST_STATE_NONE,
    PLACE_REQUEST_STATE_IN_PROGRESS,
    PLACE_REQUEST_STATE_SUCCESS,
    PLACE_REQUEST_STATE_FAIL,
};
// what a unit is searched for
enum FindUnitForPlayerCheck
{
    FIND_UNIT_FOR_PLAYER_CHECK_PUT,
    FIND_UNIT_FOR_PLAYER_CHECK_PLANT,
    FIND_UNIT_FOR_PLAYER_CHECK_DISPLAY, // (a design)
};

// The requests ask the host to change a unit; there are 4. They return a handle (-1: no space or none free).
// drops an item near the player
s32 RequestThrow(const SvFgName* item);
// replace: what is there now, item2: what the player loses
s32 RequestPlace(PlaceType type, const SvFgName& replace, const SvFgName& item, const SvFgName& item2, s32 x, s32 z,
                 u8 layer, u8 treeFallDirection, u8 shakeType, bool isTreeFelled, u8 treeCutCount);
// a request that is not in progress any more is free after this
PlaceRequestState GetPlaceRequestState(s32 handle);

// the change of a unit that is being shown (-1: none)
s32 FindPlaceAction(s32 x, s32 z, stage::Name stage);
// what keeps a unit until its change is over (-1: nothing; only the host knows about all)
s32 GetUnitLockHandle(u8 x, u8 z, stage::Name stage);
// takes away what is shown at a unit (removeRunning: also what still moves there); what is in the field is shown anew
void RefreshUnit(s32 x, s32 z, bool removeRunning);

// whether the unit is free
bool IsPlaceableUnit(s32 x, s32 z, stage::Name stage, FindUnitForPlayerCheck check, bool avoidPlayers);
// whether the player at this place can reach the unit (not over a cliff)
bool Func614B90(s32 x, s32 z, const nn::math::VEC3* position);
// a free unit at the player or beside
bool FindPlaceableUnitAroundPlayer(s32& x, s32& z, u8& layer, FindUnitForPlayerCheck check, bool placeInFront);
} // namespace fgobj
