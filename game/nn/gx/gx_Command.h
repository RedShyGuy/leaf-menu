#pragma once

#include "types.h"

// the commands of the graphics chip
extern "C" {
// Adds commands to those of this frame (each is a value, a header and the values that follow it; the size is a multiple of 8)
void nngxAdd3DCommand(const void* pCommands, s32 size, bool isCopied);
}
