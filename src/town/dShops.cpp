#include "town/dShops.h"

#include "common/dSettings.h"
#include "leaf/dHook.h"
#include "netgame/netgame_Api.h"
#include "nn/fnd/fnd_DateTime.h"
#include "time/time_Api.h"

LEAF_HOOK(ShopDate, const nn::fnd::DateTimeParameters* (*)());
LEAF_HOOK(ShopMusicHour, s32 (*)());

namespace shops {
namespace {
// every shop is open at noon, with every ordinance
const s8 OPEN_HOUR = 12;
nn::fnd::DateTimeParameters s_Date;

// (as a guest the shops are those of the host)
bool IsAlwaysOpen()
{
    return g_Settings.areShopsOpen && netgame::GetNetgameType() != netgame::TYPE_DREAM &&
           (!netgame::IsMultiPlayer() || netgame::GetMyPlayerNo() == netgame::PLAYER_NO_HOST);
}

// the date that a shop compares with its hours
const nn::fnd::DateTimeParameters* OnShopDate()
{
    const nn::fnd::DateTimeParameters* now = time::GetCurrentDate();
    if (!IsAlwaysOpen()) {
        return now;
    }
    nn::fnd::DateTimeParameters date = *now;
    date.hour = OPEN_HOUR;
    s_Date = date;
    return &s_Date;
}

// the hour by which the shops change to the music for closing time
s32 OnShopMusicHour()
{
    return IsAlwaysOpen() ? OPEN_HOUR : time::GetCurrentDate()->hour;
}
} // namespace

void Initialize()
{
    *LeafHook_ShopDate = OnShopDate;
    *LeafHook_ShopMusicHour = OnShopMusicHour;
}
} // namespace shops
