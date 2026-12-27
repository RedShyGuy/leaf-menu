#pragma once

#include "types.h"

// the characters of a place (only what is used is here)
class BsNpcMgr
{
public:
    BsNpcMgr() = delete;

    // whether one of them stands on the unit
    bool IsActorUnit(s32 x, s32 z) const;

    static BsNpcMgr* s_pInstance; // (NULL: there are none)
};
