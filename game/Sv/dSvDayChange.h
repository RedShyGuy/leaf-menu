#pragma once

#include "types.h"

// The town catches up on the days since the last time (none: nothing grows). Runs while a town or a place is loaded, before
// anything is shown.
void UpdateDayChange(bool isWhilePlaying);

// (the name in the decomp is its address) the same when the saved town is loaded, e.g. at the start of the game, and then what
// the players have to know of the new day
void Func116D0C();
