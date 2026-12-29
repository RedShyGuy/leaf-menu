#include "villagers/dMoving.h"

#include "Sv/dSvGardenPlus.h"
#include "Sv/dSvNpc.h"
#include "common/dSettings.h"
#include "leaf/dHook.h"
#include "netgame/netgame_Api.h"

// all in the day change of the villagers, in this order
LEAF_HOOK(VillagersLeave, bool (*)(SvVillagers* villagers));
LEAF_HOOK(VillagerArrives, bool (*)(SvVillagers* villagers, s32 days, bool isRandom));
LEAF_HOOK(VillagerWish, void (*)(SvVillagers* villagers));

namespace moving {
namespace {
// (a guest has the town of the host in memory)
bool IsOwnTown()
{
    return netgame::GetNetgameType() != netgame::TYPE_DREAM &&
           (!netgame::IsMultiPlayer() || netgame::GetMyPlayerNo() == netgame::PLAYER_NO_HOST);
}

// As when the player asks the villager to stay. Who has packed already is not asked anymore.
void EndWish(SvVillagers* villagers)
{
    if (villagers->wishVillager >= 0) {
        villagers->wishVillager = -1;
        villagers->wishDays = 0;
    }
}

// Those who come from other towns wait in two places. The game empties both in every day change, whether somebody came or not.
void SendAway(SvNpcData* data)
{
    if (!data->visitArrival.IsInvited()) {
        ClearKeptVillager(data->departed, 1, 0);
    }
    ClearKeptVillager(data->departed, 1, 1);
}

// who has packed leaves (first of all: the wish has to wait until then, both use the same count of days)
bool OnVillagersLeave(SvVillagers* villagers)
{
    const bool hasLeft = villagers->RemoveMovingOutVillager();
    if (IsOwnTown()) {
        if (g_Settings.isMovingOutStopped) {
            EndWish(villagers);
        }
        if (g_Settings.isMovingInStopped) {
            SendAway(&GetGardenData()->GetNpcData());
        }
    }
    return hasLeft;
}

bool OnVillagerArrives(SvVillagers* villagers, s32 days, bool isRandom)
{
    return Func10CB0C(villagers, days, isRandom && !(g_Settings.isMovingInStopped && IsOwnTown()));
}

// a villager gets the wish to move away
void OnVillagerWish(SvVillagers* villagers)
{
    if (!g_Settings.isMovingOutStopped || !IsOwnTown()) {
        villagers->Func110448();
    }
}
} // namespace

void Initialize()
{
    *LeafHook_VillagersLeave = OnVillagersLeave;
    *LeafHook_VillagerArrives = OnVillagerArrives;
    *LeafHook_VillagerWish = OnVillagerWish;
}
} // namespace moving
