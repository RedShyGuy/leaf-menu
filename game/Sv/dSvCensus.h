#pragma once

#include "types.h"

// what the game counts in the town (only what is used is here)
class SvCensus
{
public:
    SvCensus() = delete;

    void AddBellsEarned(s32 bells);
};

SvCensus* GetCensus();
