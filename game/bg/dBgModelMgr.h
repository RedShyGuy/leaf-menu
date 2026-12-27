#pragma once

#include "types.h"

namespace g3d {
class ResourceLoader;
} // namespace g3d

// the models of the ground, one file for each acre (only what is used is here)
class BgModelMgr
{
public:
    BgModelMgr() = delete;

    g3d::ResourceLoader* GetLoader(u32 x, u32 z);
};
