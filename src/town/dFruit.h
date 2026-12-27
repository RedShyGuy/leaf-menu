#pragma once

#include "leaf/dEntry.h"

// The fruit of the town: it decides prices, perfect fruit, planting and what the villagers say. Trees stay as they are.
namespace fruit {
// the index in the order of the game: apple, orange, pear, peach, cherry
s32 Get();
leaf::Message Set(s32 index);
} // namespace fruit
