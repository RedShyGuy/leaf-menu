#include "town/dTurnips.h"

#include "Sv/dSvGardenPlus.h"
#include "common/dState.h"
#include "time/time_Api.h"

namespace turnips {
namespace {
const s32 PRICE_MIN = 1; // (0: the shop does not buy them)
const s32 MORNING_BEGIN = 6;
const s32 MORNING_END = 12;

u32 GetIndex()
{
    const nn::fnd::DateTimeParameters* now = time::GetCurrentDate();
    if (now->dayOfWeek == nn::fnd::DAY_OF_WEEK_SUNDAY) {
        return SvTurnipPrices::MONDAY;
    }
    const bool isMorning = now->hour >= MORNING_BEGIN && now->hour < MORNING_END;
    return now->dayOfWeek * 2 + (isMorning ? 0 : 1);
}
} // namespace

s32 GetPrice()
{
    SvGardenPlus* garden = GetGardenPlus();
    const u32 index = GetIndex();
    return garden != NULL && index < SvTurnipPrices::PRICE_NUM ? garden->data.townData.turnipPrices.prices[index].Get() : 0;
}

leaf::Message SetPrice(s32 price)
{
    const leaf::Message message = state::CheckOwnTown();
    if (!message.IsNone()) {
        return message;
    }
    SvTurnipPrices& turnips = GetGardenPlus()->data.townData.turnipPrices;
    for (u32 i = SvTurnipPrices::MONDAY; i < SvTurnipPrices::PRICE_NUM; i++) {
        turnips.prices[i].Set(price < PRICE_MIN ? PRICE_MIN : price);
    }
    return NULL;
}
} // namespace turnips
