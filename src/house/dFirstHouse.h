#pragma once

#include "types.h"

struct SvPlayerHouse;

// the step from the tent to the first house
namespace house {
enum State
{
    STATE_TENT,    // the down payment is not made
    STATE_ORDERED, // it is ready on the next day
    STATE_BUILT,
};

// (player: 0 to 3; only after the introduction: before it they may not even have a tent)
State GetState(u32 player);
// STATE_TENT: what Tom Nook does after the down payment (the player pays nothing), and the house stands at once
void Order(u32 player, u16 roofItem);
// STATE_ORDERED: the house stands at once
void Finish(u32 player);
} // namespace house
