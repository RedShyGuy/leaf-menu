#pragma once

#include "types.h"

// a face as the library of the system keeps it
struct CFLStoreData
{
    /* 0x0000 */ u32 data[0x18]; // (the end is a check sum)
};
ASSERT_SIZE(CFLStoreData, 0x60);

// the check sum is right, and every part of the face exists
bool CFLi_IsValidStoreDataInner(const CFLStoreData* data);
