#pragma once

#include "leaf/dEntry.h"

// The clock of the game, in the window the game itself has for it on the first screen. The clock of the console stays.
//
// The game does the rest as when the player has changed it there: on another day (also an earlier one) it saves and lets the new day
// begin, else only the time changes.
namespace gameclock {
leaf::Message Open();
} // namespace gameclock
