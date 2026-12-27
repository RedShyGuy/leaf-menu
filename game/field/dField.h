#pragma once

#include "stage/stage_Api.h"
#include "types.h"

class SvFgName;

// the ground of an acre (only what is used is here)
struct BgInfo
{
    u16 name; // 0x0
};
// the name of its model and of the texture with the grass in it
const char* GetBgNameString(u32 name);

// the ground of a place with what lies and grows there (only what is used is here)
class Field
{
public:
    // what is at a unit (NULL: the player never gets there)
    const SvFgName* GetFg(s32 x, s32 z, u8 layer) const;
    // an acre (NULL: outside)
    BgInfo* GetBg(s32 acreX, s32 acreZ);
};

// puts an item into the field of this console, without showing it
void ReplaceFieldItem(s32 x, s32 z, u8 layer, stage::Name stage, const SvFgName& item);
