#pragma once

#include "types.h"

namespace stage {
// changes the place
class TransitionMgr
{
public:
    TransitionMgr() = delete; // (only what is used is here)

    // The town is loaded and the player comes out of the house of a player (owner: 0 to 3). false: a change is running.
    bool TransitionToPlayerHouse(u8 owner, u8 typeA, u8 faderA, u8 typeB, u8 faderB);
};

TransitionMgr* GetTransitionMgr();
} // namespace stage
