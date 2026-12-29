#pragma once

#include "leaf/dEntry.h"

// What the shop pays for a turnip, one price for the whole week. The game makes new prices with a new week, or when its clock goes
// back.
namespace turnips {
// A full stack is worth one bag of 99,000 Bells then, so there is always room for the money. (The game itself: up to 660.)
const s32 PRICE_MAX = 990;

// the price now, on Sunday the one of Monday
s32 GetPrice();
leaf::Message SetPrice(s32 price);
} // namespace turnips
