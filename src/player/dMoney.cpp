#include "player/dMoney.h"

#include "Sv/dSvCensus.h"
#include "Sv/dSvPlayer.h"
#include "common/dState.h"

namespace money {
namespace {
// the message why nothing can be changed now, or none
leaf::Message Check()
{
    const leaf::Message message = state::CheckOwnTown();
    if (message.IsNone() && SvGetCurrentPlayer() == NULL) {
        return leaf::Warning("NotOwnTown_Text");
    }
    return message;
}

template <SvEncValue SvPlayer::*VALUE>
s32 Get()
{
    const SvPlayer* player = SvGetCurrentPlayer();
    return player != NULL ? (player->*VALUE).Get() : 0;
}

template <SvEncValue SvPlayer::*VALUE>
leaf::Message Set(s32 value)
{
    const leaf::Message message = Check();
    if (message.IsNone()) {
        (SvGetCurrentPlayer()->*VALUE).Set(value);
    }
    return message;
}
} // namespace

s32 GetWallet()
{
    return Get<&SvPlayer::pocketMoney>();
}

leaf::Message SetWallet(s32 bells)
{
    const leaf::Message message = Check();
    if (message.IsNone()) {
        Func2C0284(&SvGetCurrentPlayer()->inventory, bells);
    }
    return message;
}

s32 GetSavings()
{
    return Get<&SvPlayer::bankAmount>();
}

leaf::Message SetSavings(s32 bells)
{
    const leaf::Message message = Set<&SvPlayer::bankAmount>(bells);
    if (message.IsNone()) {
        // (as the machine in the post office does)
        GetCensus()->UpdateAbdBalance(bells);
    }
    return message;
}

s32 GetMedals()
{
    return Get<&SvPlayer::medalAmount>();
}

leaf::Message SetMedals(s32 medals)
{
    return Set<&SvPlayer::medalAmount>(medals);
}

s32 GetCoupons()
{
    return Get<&SvPlayer::meowCoupons>();
}

leaf::Message SetCoupons(s32 coupons)
{
    return Set<&SvPlayer::meowCoupons>(coupons);
}
} // namespace money
