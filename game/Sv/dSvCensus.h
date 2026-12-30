#pragma once

#include "types.h"

// what the game counts in the town (only what is used is here)
class SvCensus
{
public:
    SvCensus() = delete;

    void AddBellsEarned(s32 bells);
    // the savings of the current player and the sum of all players
    void UpdateAbdBalance(s32 bells);
};

SvCensus* GetCensus();

const u32 CENSUS_VALUE_SMARTPHONE_TICKETS = 79;

// whether the page of the census has a row for the value
bool IsCensusValueShown(u32 value);
