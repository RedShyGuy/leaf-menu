#pragma once

#include "types.h"

enum SvPwpUnlockId
{
    SV_PWP_UNLOCK_DEFAULT = 0, // the public works that are there from the beginning
};

// a structure and the unit where it stands
struct SvStrc
{
    static const u32 NUM = 58; // of the town, with the two of an event

    u16 id;
    u8 x;
    u8 z;
};
ASSERT_SIZE(SvStrc, 0x4);

// the public works and structures of the town (cut off, only what is used is here)
struct SvStrcData
{
    SvStrcData() = delete;

    void UnlockPwp(SvPwpUnlockId index);

    /* 0x0000 */ u8 unk_0x0[8];
    /* 0x0008 */ SvStrc strcs[SvStrc::NUM];
};
