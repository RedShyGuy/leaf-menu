#pragma once

#include "leaf/dEntry.h"
#include "types.h"

namespace itemplace {
// Puts an item to the player as if it was dropped or planted, so all players see it. What the player cannot walk through
// goes to one of the eight places around the player, in front if possible. Returns why it does not work.
// number: itemobject::MakeItem
leaf::Message Place(u16 number);
// in every frame, also with a closed menu: the game only gives a request back when somebody asks for its result
void Update();
} // namespace itemplace
