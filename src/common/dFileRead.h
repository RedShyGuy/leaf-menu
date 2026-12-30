#pragma once

#include "types.h"

namespace ssys::ma {
class File;
} // namespace ssys::ma

namespace fileread {
// one part of an open file of the game (false: it is not there completely)
bool ReadAt(ssys::ma::File* file, u32 offset, void* buffer, s32 size);
} // namespace fileread
