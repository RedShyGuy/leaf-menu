#include "protection/dSystemCheck.h"

#include <cstring>

#include "Sv/dSvGardenPlus.h"
#include "netgame/dNetGameMgr.h"
#include "protection/dCheckSettings.h"
#include "protection/dItemCheck.h"
#include "protection/dMiiCheck.h"
#include "protection/dPacketCheck.h"

namespace systemcheck {
namespace {
using namespace protection;
using netgame::NetGameMgr;

const u32 NPC_INFO_SIZE = 50;
const u32 ENTRY_DATA_SIZE = 0x89D;
const u32 STAGE_ENTRIES_SIZE = 3 * sizeof(u16); // of the players without the own one
const u32 ISLAND_PARAM_SIZE = 0x10;
const u32 SAVE_BLOCK_SIZE = 0x2520;

#pragma pack(push, 1)
// SYSTEM_PACKET_TOWN_DATA (the place of the player can follow)
struct TownDataPacket
{
    SvPlayer player;
    u8 hasKatie;
    u8 saveBlock[SAVE_BLOCK_SIZE];
    u8 npcInfo[NPC_INFO_SIZE];
};

struct PlayerDataPacket
{
    SvPlayer player;
    u8 npcInfo[NPC_INFO_SIZE];
};

struct RandomMatchPacket
{
    u8 saveNo;
    u8 entryData[ENTRY_DATA_SIZE];
    u8 states[netgame::PacketQueue::STATE_BUFFER_SIZE];
    u8 stageEntries[STAGE_ENTRIES_SIZE];
    u8 islandParam[ISLAND_PARAM_SIZE];
    SvPlayer player;
    SvIslandMap islandMap;
    u8 npcInfo[NPC_INFO_SIZE];
    u32 timestamp;
};

struct IslandDataPacket
{
    u8 islandParam[ISLAND_PARAM_SIZE];
    SvIslandMap islandMap;
};

// what comes in front of the first part of the town
struct SaveDataHeader
{
    u8 saveNo;
    u8 flag;
    u8 npcInfo[NPC_INFO_SIZE];
    u8 entryData[ENTRY_DATA_SIZE];
    u8 states[netgame::PacketQueue::STATE_BUFFER_SIZE];
    u8 stageEntries[STAGE_ENTRIES_SIZE];
};
#pragma pack(pop)

// the last part of the town has arrived, but the player is not there yet
bool s_IsTownComplete;

void CleanPlayer(SvPlayer* player)
{
    if (IsItemCheckOn()) {
        itemcheck::Clean(player->outfit, SvPlayer::OUTFIT_NUM, false);
        SvFgNameData* held = &player->outfit[SvPlayer::OUTFIT_HELD_ITEM];
        if (!itemcheck::IsPlaceable(*held, false)) {
            itemcheck::Remove(held);
        }
        for (SvMannequin& mannequin : player->mannequins) {
            itemcheck::Clean(mannequin.parts, SvMannequin::PART_NUM, false);
        }
    }
    if (IsDataCheckOn()) {
        miicheck::Clean(&player->playerMii);
    }
    if (IsBadgeCheckOn()) {
        for (u8& level : player->badgeLevels) {
            level = level > SvPlayer::BADGE_LEVEL_MAX ? 0 : level;
        }
    }
}

void CleanIsland(SvIslandMap* island)
{
    if (IsItemCheckOn()) {
        itemcheck::CleanField(island->items, SvIslandMap::ITEM_NUM);
    }
}

void CleanRoom(SvRoom* room)
{
    itemcheck::Clean(room->items, SvRoom::ITEM_NUM, true);
    itemcheck::Clean(room->topItems, SvRoom::TOP_ITEM_NUM, true);
    itemcheck::Clean(&room->wallpaper, 1, false);
    itemcheck::Clean(&room->flooring, 1, false);
    itemcheck::Clean(&room->playingSong, 1, false);
    itemcheck::Clean(&room->nextSong, 1, false);
}

// the town of the host in memory (the own one lies on the SD card or the game card and does not change)
void CleanTown(SvGardenData* garden)
{
    for (SvPlayer& player : garden->players.players) {
        CleanPlayer(&player);
    }
    CleanIsland(&garden->townData.islandMap);
    if (!IsItemCheckOn()) {
        return;
    }
    itemcheck::CleanField(garden->townData.townMap.items, SvTownMap::ITEM_NUM);
    for (SvPlayerHouse& house : garden->townData.houses) {
        for (SvRoom& room : house.rooms) {
            CleanRoom(&room);
        }
    }
}

// The data starts with the position in SaveDataHeader and SvGardenData together, then follows a part of them.
bool CheckSaveData(u8* data, u32 size)
{
    // Only somebody who is coming gets a town. Otherwise it would replace the one the player is in, also the own one.
    if (size < sizeof(u32) || NetGameMgr::s_pInstance->m_IsInNetgame) {
        return false;
    }
    u32 position;
    std::memcpy(&position, data, sizeof(position));
    u8* part = data + sizeof(position);
    u32 rest = size - sizeof(position);
    if (position < sizeof(SaveDataHeader)) {
        SaveDataHeader* header = reinterpret_cast<SaveDataHeader*>(part);
        if (rest < sizeof(SaveDataHeader) || header->saveNo >= SvPlayerData::PLAYER_NUM) {
            return false;
        }
        packetcheck::CheckStateBuffer(header->states);
        part += sizeof(SaveDataHeader);
        rest -= sizeof(SaveDataHeader);
    } else {
        position -= sizeof(SaveDataHeader);
    }
    if (position > SvGardenData::SIZE || rest > SvGardenData::SIZE - position) {
        return false;
    }
    s_IsTownComplete |= position + rest == SvGardenData::SIZE;
    if (!s_IsTownComplete) {
        return true;
    }
    // An item can lie in two parts, so the town is repaired as a whole: put the part in, as the game does right after this,
    // and give the game the repaired one.
    SvGardenData* garden = GetGardenData();
    u8* place = reinterpret_cast<u8*>(garden) + position;
    std::memcpy(place, part, rest);
    CleanTown(garden);
    std::memcpy(part, place, rest);
    return true;
}

// the data only the host sends
bool IsFromHost(u32 kind)
{
    switch (kind) {
    case netgame::SYSTEM_PACKET_CLOCK:
    case netgame::SYSTEM_PACKET_SAVE_DATA:
    case netgame::SYSTEM_PACKET_ENTRY_START:
    case netgame::SYSTEM_PACKET_RANDOM_MATCH_DATA:
    case netgame::SYSTEM_PACKET_STAGES:
    case netgame::SYSTEM_PACKET_ISLAND_DATA:
        return true;
    default:
        return false;
    }
}

// the smallest size with which the game reads nothing that lies behind
u32 GetSizeMin(u32 kind)
{
    switch (kind) {
    case netgame::SYSTEM_PACKET_TOWN_DATA:
        return sizeof(TownDataPacket);
    case netgame::SYSTEM_PACKET_PLAYER_DATA:
        return sizeof(PlayerDataPacket);
    case netgame::SYSTEM_PACKET_RANDOM_MATCH_DATA:
        return sizeof(RandomMatchPacket);
    case netgame::SYSTEM_PACKET_ISLAND_DATA:
        return sizeof(IslandDataPacket);
    default:
        return 0;
    }
}
} // namespace

bool Check(u32 kind, u8* data, u32 size, netgame::PlayerNo sender)
{
    if (IsDataCheckOn() && IsFromHost(kind) &&
        (sender != netgame::PLAYER_NO_HOST || NetGameMgr::s_pInstance->m_MyPlayerNo == netgame::PLAYER_NO_HOST)) {
        return false;
    }
    if (size < GetSizeMin(kind)) {
        return false;
    }
    switch (kind) {
    case netgame::SYSTEM_PACKET_TOWN_DATA:
    case netgame::SYSTEM_PACKET_PLAYER_DATA:
        CleanPlayer(reinterpret_cast<SvPlayer*>(data));
        return true;
    case netgame::SYSTEM_PACKET_RANDOM_MATCH_DATA: {
        RandomMatchPacket* packet = reinterpret_cast<RandomMatchPacket*>(data);
        packetcheck::CheckStateBuffer(packet->states);
        CleanPlayer(&packet->player);
        CleanIsland(&packet->islandMap);
        return true;
    }
    case netgame::SYSTEM_PACKET_ISLAND_DATA:
        CleanIsland(&reinterpret_cast<IslandDataPacket*>(data)->islandMap);
        return true;
    case netgame::SYSTEM_PACKET_SAVE_DATA:
        return CheckSaveData(data, size);
    default:
        return true;
    }
}

void Update()
{
    const NetGameMgr* mgr = NetGameMgr::s_pInstance;
    if (mgr == NULL || !mgr->m_IsInNetSession || mgr->m_IsInNetgame) {
        s_IsTownComplete = false;
    }
}
} // namespace systemcheck
