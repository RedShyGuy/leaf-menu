#pragma once

#include "nn/fnd/fnd_DateTime.h"
#include "types.h"

// a time in the save
struct __attribute__((packed)) SvTime
{
    s64 nanoSeconds;
};
ASSERT_SIZE(SvTime, 0x8);

namespace time {
extern nn::fnd::DateTimeParameters s_CurrentDate;

// the date of the game
inline const nn::fnd::DateTimeParameters* GetCurrentDate()
{
    return &s_CurrentDate;
}
// changes the clock of the game, not the one of the console
void SetCurrentDate(const nn::fnd::DateTimeParameters& date);
// puts the difference to the clock of the console into the save
void SaveOffset();
bool SvTimeIsValid(const SvTime* time);
nn::fnd::DateTimeParameters SvTimeToParameters(const SvTime* time);
// the whole days from b to a
s32 Func2FD4D8(const nn::fnd::DateTimeParameters* a, const nn::fnd::DateTimeParameters* b, bool isFirstDayRight);
} // namespace time
