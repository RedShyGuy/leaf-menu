#pragma once

#include "types.h"

// the main loop of the game (only what is used is here)
struct UlcdFramework
{
    UlcdFramework() = delete;

    static UlcdFramework* GetInstance();

    u8 unk_0x0[0x70];
    u32 waitVBlankCount; // 0x70 the V-Blanks per frame (2: 30 frames per second)
};
static_assert(offsetof(UlcdFramework, waitVBlankCount) == 0x70);
