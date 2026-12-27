#pragma once

#include "types.h"
#include "nw/gfx/res/gfx_ResGraphicsFile.h"

namespace g3d {
// a loaded graphics file
class ResourceLoader
{
public:
    ResourceLoader() = delete; // (the class is larger, only what is used is here)

    void* m_pVtable;                                  // 0x0
    void* m_pBuffer;                                  // 0x4
    nw::gfx::res::ResGraphicsFileData* m_pGraphicsFile; // 0x8
};
} // namespace g3d
