#pragma once

#include "fgobj/fgobj_Api.h"
#include "leaf/dEntry.h"
#include "types.h"

class SvFgName;

// Where something may be put: the rules of the game, or any free unit outdoors with the switch "Place Anywhere". It counts for
// what the player drops, plants and displays by hand, and for the windows of the cheats.
namespace itemground {
// what the game tests the ground for
fgobj::FindUnitForPlayerCheck GetCheck(const SvFgName& item);

// whether the unit is free and the ground is right
bool CanPlace(s32 x, s32 z, fgobj::FindUnitForPlayerCheck check);
// whether the ground is right, whatever lies there now
bool CanReplace(s32 x, s32 z, fgobj::FindUnitForPlayerCheck check);
// A free unit for the player, as fgobj::FindPlaceableUnitAroundPlayer. isBeside: not where the player stands.
bool FindUnit(s32* x, s32* z, fgobj::FindUnitForPlayerCheck check, bool isInFront, bool isBeside);

// Asks the game to put the item there, so all players see it: fgobj::GetPlaceRequestState (HANDLE_NONE: no request is free).
const s32 HANDLE_NONE = -1;
s32 RequestPlace(const SvFgName& item, s32 x, s32 z);

// the switch
s32 Get();
leaf::Message Set(s32 value);
// sets the hook, once at the start
void Initialize();
} // namespace itemground
