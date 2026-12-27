#pragma once

#include "types.h"
#include "bg/dBgModelMgr.h"

namespace g3d {
class ResourceLoader;
} // namespace g3d

// the manager of the ground of the places outside, of ModuleOutdoor.cro (only what is used is here)
class BsOutdoorViewMgr
{
public:
    BsOutdoorViewMgr() = delete;

    // (a BgModelMgr, which is not complete here)
    BgModelMgr* GetGroundModels() { return reinterpret_cast<BgModelMgr*>(m_GroundModels); }

    u8 unk_0x0[0x2054];
    u8 m_GroundModels[1]; // 0x2054
};
static_assert(offsetof(BsOutdoorViewMgr, m_GroundModels) == 0x2054);
// (NULL: not there)
extern BsOutdoorViewMgr* g_pOutdoorViewMgr;
// (the name in the decomp is its address) the loaded file with the grass texture "tex_grass" (NULL: none). Only call it
// while the manager is there: it jumps into the module.
g3d::ResourceLoader* Func1502A8(void* outdoorViewMgr);
