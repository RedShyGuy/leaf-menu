#pragma once

#include "types.h"

// The sizes of the town and the island, in units. An acre at the edge can be seen, but nothing lies there.
namespace fieldsize {
const s32 ACRE_SIZE = 16;
const s32 ACRE_NUM_X = 7;
const s32 ACRE_NUM_Z = 6;
const s32 SIZE_X = ACRE_NUM_X * ACRE_SIZE;
const s32 SIZE_Z = ACRE_NUM_Z * ACRE_SIZE;
} // namespace fieldsize
