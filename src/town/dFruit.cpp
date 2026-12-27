#include "town/dFruit.h"

#include "Sv/dSvGardenPlus.h"
#include "common/dState.h"

namespace fruit {
s32 Get()
{
    SvGardenPlus* garden = GetGardenPlus();
    return garden != NULL ? item::GetIndex(garden->data.townData.dayInfo.townFruit) : 0;
}

leaf::Message Set(s32 index)
{
    const leaf::Message message = state::CheckOwnTown();
    if (!message.IsNone()) {
        return message;
    }
    SvGardenData& data = GetGardenPlus()->data;
    const SvFgName fruit = SvFgName::MakeOfKind(item::KIND_FRUIT, index);
    data.townData.dayInfo.townFruit = fruit;
    // (every player has a copy for visits; the game only renews it when a place is loaded)
    for (SvPlayer& player : data.players.players) {
        if (player.playerInfo.IsValid()) {
            player.townFruit = fruit;
        }
    }
    return NULL;
}
} // namespace fruit
