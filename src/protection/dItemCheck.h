#pragma once

#include "Sv/dSvFgName.h"

// Items the game cannot show or hold. The model of an unknown item does not exist, and the game does not test that.
namespace itemcheck {
// for rooms, clothes and the like: no item, or one the game knows
bool IsKnown(const SvFgNameData& item);
// also one that a player can have in the hand and put down. isOutdoors: trees, flowers and holes too
bool IsPlaceable(const SvFgNameData& item, bool isOutdoors);
// a unit that belongs to a snowman or to larger furniture: only right in a field or a room, not in the hand
bool IsSlot(const SvFgNameData& item);

void Remove(SvFgNameData* item);
// what is not known goes away (rooms can have slots)
void Clean(SvFgNameData* items, u32 num, bool canHaveSlots);
// the same for a field outdoors: what is not placeable goes away
void CleanField(SvFgNameData* items, u32 num);
} // namespace itemcheck
