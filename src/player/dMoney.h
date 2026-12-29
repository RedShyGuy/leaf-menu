#pragma once

#include "leaf/dEntry.h"

// What the player owns, up to the limits of the game: it counts wrong above them.
namespace money {
const s32 WALLET_MAX = 99999;
const s32 SAVINGS_MAX = 999999999;
const s32 MEDALS_MAX = 99999;
const s32 COUPONS_MAX = 99999;

s32 GetWallet();
leaf::Message SetWallet(s32 bells);
// The post office gives presents and Phineas a badge for high savings: the player keeps them.
s32 GetSavings();
leaf::Message SetSavings(s32 bells);
s32 GetMedals();
leaf::Message SetMedals(s32 medals);
s32 GetCoupons();
leaf::Message SetCoupons(s32 coupons);
} // namespace money
