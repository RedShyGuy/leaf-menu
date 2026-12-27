#pragma once

#include "types.h"

// what grows while the game is played (only what is used is here)
class BsGrowUp
{
public:
    BsGrowUp() = delete;

    // the minutes in which new shells come to the beach (13:03, 13:13 ...)
    static const s8 SHELL_MINUTE = 3;
    static const s8 SHELL_INTERVAL = 10;

    static s8 s_LastMinute; // the minute of the last frame
    static BsGrowUp* s_pInstance;

    u8 unk_0x0[0x99];
    bool m_IsFieldUpdate; // 0x99 the shells are due, but it does not work yet
};
static_assert(offsetof(BsGrowUp, m_IsFieldUpdate) == 0x99);
