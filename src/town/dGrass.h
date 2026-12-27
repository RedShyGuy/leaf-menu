#pragma once

#include "leaf/dEntry.h"

// The shapes in the grass of the town.
namespace grass {
// SvTownMap::townGrassType
s32 Get();
// also changes the grass on the screen
leaf::Message Set(s32 type);
// in every frame: ends what Set has begun
void Update();
} // namespace grass
