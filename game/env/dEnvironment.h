#pragma once

#include "types.h"

namespace env {
// a column of the table of the seasons
enum SeasonColumn
{
    SEASON_COLUMN_GROUND = 0, // what covers the ground: the number of the grass textures (0 to 9)
};

// (column: SeasonColumn)
s32 GetCurrentSeasonValue(s32 column);
} // namespace env
