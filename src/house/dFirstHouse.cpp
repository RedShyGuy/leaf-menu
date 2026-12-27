#include "house/dFirstHouse.h"

#include "Sv/dSvGardenPlus.h"

namespace house {
namespace {
SvPlayerHouse& GetHouse(u32 player)
{
    return GetGardenPlus()->data.townData.houses[player];
}

SvPlayer& GetPlayer(u32 player)
{
    return GetGardenPlus()->data.players.players[player];
}
} // namespace

State GetState(u32 player)
{
    if (GetHouse(player).exterior1.houseSize != 0) {
        return STATE_BUILT;
    }
    return GetPlayer(player).playerFlags.tomNookDownFirstPayment ? STATE_ORDERED : STATE_TENT;
}

void Order(u32 player, u16 roofItem)
{
    SvPlayerHouse& house = GetHouse(player);
    SvPlayer& save = GetPlayer(player);
    const SvFgName roof(roofItem);
    // (orders the house)
    Func24E000(&house, SV_ROOM_MAIN);
    house.SetExterior2Roof(&roof);
    save.UpdateDebt(SV_ROOM_MAIN);
    save.playerFlags.tomNookDownFirstPayment = 1;
    save.playerFlags.tomNookToldYouFirstPayment = 1;
    Finish(player);
}

void Finish(u32 player)
{
    // (the day change of the game for the outside and the main room, but not for the cockroaches and the other rooms)
    SvPlayerHouse& house = GetHouse(player);
    Func10BA08(&house, player, 1);
    Func10B9AC(&house.rooms[SV_ROOM_MAIN], player, SV_ROOM_MAIN, 1);
    // (and that of the player: else Tom Nook and the bank say that the loan is 0)
    GetPlayer(player).dayFlags.isDebtNew = 0;
}
} // namespace house
