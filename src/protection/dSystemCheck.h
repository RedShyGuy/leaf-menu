#pragma once

#include "netgame/netgame_Api.h"
#include "types.h"

// The data that consoles send once when somebody comes: players, the town and the island.
namespace systemcheck {
// Repairs what has arrived from sender (data: behind the head). false: the game must not get it
bool Check(u32 kind, u8* data, u32 size, netgame::PlayerNo sender);
// has to be called in every frame
void Update();
} // namespace systemcheck
