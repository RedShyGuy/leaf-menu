#pragma once

#include "types.h"
#include "Sv/dSvFgName.h"

// a letter (only what is used is named)
struct SvMail
{
    /* 0x0000 */ u8 unk_0x0[0x274];
    /* 0x0274 */ SvFgNameData attachedItem;
    /* 0x0278 */ u8 unk_0x278[8];
};
ASSERT_SIZE(SvMail, 0x280);
