#pragma once

#include "types.h"

// The states and packets that the consoles send to each other all the time. The handlers of the game trust them.
namespace packetcheck {
// Repairs what has arrived (data: behind the head, starts with netgame::BatchHeader). A packet that is not right
// becomes one that does nothing. If a size is wrong, all from there on is cut off.
void Check(u8* data, u32 size);
// Repairs all states as a console sends them to somebody who is coming (netgame::PacketQueue::STATE_BUFFER_SIZE).
void CheckStateBuffer(u8* states);
// has to be called in every frame
void Update();
} // namespace packetcheck
