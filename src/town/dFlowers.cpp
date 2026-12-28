#include "town/dFlowers.h"

#include "Sv/dSvFgName.h"
#include "common/dSettings.h"
#include "fgobj/fgobj_Api.h"
#include "field/dFdInfo.h"
#include "field/dField.h"
#include "leaf/dHook.h"
#include "math/dRandom.h"
#include "netgame/dPacketQueue.h"
#include "netgame/netgame_Api.h"
#include "stage/stage_Api.h"

LEAF_HOOK(FlowerTrampleRandom, f32 (*)(f32 max));
LEAF_HOOK(FlowerTramplePacket, void (*)(netgame::TramplePacket* packet));

namespace flowers {
namespace {
// A flower that broke for a visitor and still stands here. It is sent back a little later: the other visitors have to get
// the packet of the one who ran over it first.
struct Flower
{
    u8 stage;
    u8 x;
    u8 z;
    u8 frames; // 0: free
};
const u32 FLOWER_MAX = 32;
const u8 WAIT_FRAMES = 60;
Flower s_Flowers[FLOWER_MAX];

bool IsFlower(const SvFgName& item)
{
    const u8 kind = item.GetFgKind();
    return SvFgName::IsFlowerFgKind(kind) || kind == SvFgName::FG_KIND_WILTED_FLOWER;
}

bool IsHost()
{
    return netgame::IsMultiplePlayer() && netgame::GetMyPlayerNo() == netgame::PLAYER_NO_HOST;
}

const SvFgName* GetFg(u8 stage, u8 x, u8 z)
{
    const Field* field = stage::GetField(GetFieldName(static_cast<stage::Name>(stage)));
    return field != NULL ? field->GetFg(x, z, 0) : NULL;
}

// (false: too many at once)
bool Add(const netgame::TramplePacket& packet)
{
    Flower* free = NULL;
    for (Flower& flower : s_Flowers) {
        if (flower.frames == 0) {
            free = &flower;
        } else if (flower.stage == packet.stage && flower.x == packet.x && flower.z == packet.z) {
            flower.frames = WAIT_FRAMES;
            return true;
        }
    }
    if (free == NULL) {
        return false;
    }
    *free = {packet.stage, packet.x, packet.z, WAIT_FRAMES};
    return true;
}

void SendBack(const Flower& flower, const SvFgName& item)
{
    const netgame::TramplePacket packet = {{item.id, item.flags}, flower.stage, flower.x, flower.z, 0};
    netgame::EnqueuePacket(netgame::PACKET_DIRECT_PLACE, netgame::PLAYER_NO_TARGET_ALL, &packet, sizeof(packet));
}

// the game breaks the flower when the number is small
f32 OnTrampleRandom(f32 max)
{
    return g_Settings.areFlowersKept ? max : GetRandomF(max);
}

void OnTramplePacket(netgame::TramplePacket* packet)
{
    if (g_Settings.areFlowersKept && IsHost()) {
        const SvFgName* now = GetFg(packet->stage, packet->x, packet->z);
        if (now != NULL && now->id == packet->item.id && IsFlower(*now) && Add(*packet)) {
            return;
        }
    }
    packet->Process();
}
} // namespace

void Initialize()
{
    *LeafHook_FlowerTrampleRandom = OnTrampleRandom;
    *LeafHook_FlowerTramplePacket = OnTramplePacket;
}

void Update()
{
    for (Flower& flower : s_Flowers) {
        if (flower.frames == 0) {
            continue;
        }
        if (!IsHost()) {
            flower.frames = 0;
            continue;
        }
        if (flower.frames > 1) {
            flower.frames--;
            continue;
        }
        // (somebody is just digging there: that is sent to all by the game, so it waits)
        if (fgobj::GetUnitLockHandle(flower.x, flower.z, static_cast<stage::Name>(flower.stage)) != -1) {
            continue;
        }
        const SvFgName* now = GetFg(flower.stage, flower.x, flower.z);
        if (now != NULL && IsFlower(*now)) {
            SendBack(flower, *now);
        }
        flower.frames = 0;
    }
}
} // namespace flowers
