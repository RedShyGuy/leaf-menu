#pragma once

#include "netgame/netgame_Api.h"

class AcPlayer;

// whether the player is one of the four of the town in memory
bool PlayerIsOwnSaveValid();
// NULL: not in this place, or hidden (without includeHidden)
AcPlayer* PlayerGetActor(netgame::PlayerNo player, bool includeHidden);
// the unit of the player; false: not in this place
bool PlayerGetPosition(long& x, long& z, netgame::PlayerNo player, bool unknown);
