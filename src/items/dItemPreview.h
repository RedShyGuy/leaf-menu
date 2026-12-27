#pragma once

#include "Sv/dSvFgName.h"
#include "common/dFieldSquare.h"
#include "types.h"

// What will be put on the ground, translucent: only this console shows it, and the field does not know it.
namespace itempreview {
using fieldsquare::Unit;
const s32 UNIT_NUM = 25;

// Shows the item on the units in this frame (outdoors). Without a new call it is gone in the next one.
void Show(const SvFgName& item, const Unit* units, s32 unitNum);
// the same with a calm coloured tile on the ground (or on the water)
void ShowTiles(const Unit* units, s32 unitNum);
} // namespace itempreview
