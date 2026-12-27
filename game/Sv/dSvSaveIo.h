#pragma once

#include "types.h"

// the access to the save files
class SvSaveIo
{
public:
    // a write runs
    static bool IsSaving();
};

// a request to save or load runs
extern u8 g_SvIsSaving;
