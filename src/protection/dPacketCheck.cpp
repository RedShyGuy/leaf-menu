#include "protection/dPacketCheck.h"

#include "Other/dTourResult.h"
#include "Player/dPlayerState.h"
#include "Sv/dSvMail.h"
#include "Sv/dSvMyDesign.h"
#include "Sv/dSvPlayer.h"
#include "Sv/dSvTown.h"
#include "fgobj/fgobj_Api.h"
#include "netgame/dNetGameMgr.h"
#include "protection/dCheckSettings.h"
#include "protection/dItemCheck.h"
#include "protection/dMiiCheck.h"
#include "stage/stage_Api.h"

namespace packetcheck {
namespace {
using namespace protection;
using netgame::PlayerNo;

// where the items lie in the data of an action
struct ActionItems
{
    u8 action;
    s8 offsets[2]; // -1: none
    bool isWorn;   // clothes: also what cannot be held, e.g. the face of a Mii
};
const ActionItems ACTION_ITEMS[] = {
    {PLAYER_ACTION_DIVE_END, {0, -1}, false},
    {PLAYER_ACTION_DIVE_CATCH, {0, -1}, false},
    {PLAYER_ACTION_CHANGE_TOOL, {0, -1}, false},
    {PLAYER_ACTION_PICK_UP_WAIT, {0, -1}, false},
    {PLAYER_ACTION_PICK_UP_MAIN, {0, -1}, false},
    {PLAYER_ACTION_PUT_AWAY, {0, -1}, false},
    {PLAYER_ACTION_PUT_AWAY_FAIL, {1, -1}, false},
    {PLAYER_ACTION_PULL_MAIN, {0, -1}, false},
    {PLAYER_ACTION_PICK_UP_SHOW_OFF, {0, -1}, false},
    {PLAYER_ACTION_PICK_UP_SHOW_OFF_2, {0, -1}, false},
    {PLAYER_ACTION_DIG_HOLE, {2, -1}, false},
    {PLAYER_ACTION_DIG_OUT_ITEM, {2, -1}, false},
    {PLAYER_ACTION_AXE_WAIT, {2, -1}, false},
    {PLAYER_ACTION_AXE_BOUNCE, {2, -1}, false},
    {PLAYER_ACTION_AXE_HIT, {2, -1}, false},
    {PLAYER_ACTION_NET_CATCH, {0, -1}, false},
    {PLAYER_ACTION_NET_CATCH_PUTAWAY, {0, -1}, false},
    {PLAYER_ACTION_THROW_INSECTFISH, {0, -1}, false},
    {PLAYER_ACTION_TRANSACTION_PASS, {1, -1}, false},
    {PLAYER_ACTION_FIRE_SETOFF, {0, -1}, false},
    {PLAYER_ACTION_MENU_SHOW_OFF, {0, -1}, false},
    {PLAYER_ACTION_EAT_ITEM, {0, 4}, false},
    {PLAYER_ACTION_EAT_EVENT_ITEM, {0, 4}, false},
    {PLAYER_ACTION_ROD_CATCH, {4, -1}, false},
    {PLAYER_ACTION_ROD_CATCH_FALL, {4, -1}, false},
    {PLAYER_ACTION_ROD_CAUGHT, {0, -1}, false},
    {PLAYER_ACTION_BARBER_CHANGE_APPEARANCE, {3, -1}, true},
    {PLAYER_ACTION_BARBER_RESTORE_OUTFIT, {0, 4}, true},
    {PLAYER_ACTION_HALLOWEEN_CHANGE, {0, -1}, true},
};
// PLAYER_ACTION_CHANGE_OUTFIT: up to three items with a byte behind each
const u32 OUTFIT_ITEM_DISTANCE = 5;
const u32 OUTFIT_ITEM_NUM_OFFSET = 0x10;

// A request of a guest can change several units: a tree and its three fruits.
const u32 REQUEST_PLACE_NUM = 4;
// The changes of units that have arrived in this frame and in the last one: s_PlaceActions may not have them yet.
u32 s_PlaceNums[2];

// Addresses of the game are higher, what lies below is a number that was added to NULL.
const uptr ADDRESS_MIN = 0x100000;

PlayerNo GetMyPlayerNo()
{
    return static_cast<PlayerNo>(netgame::NetGameMgr::s_pInstance->m_MyPlayerNo);
}

bool IsStage(u8 stage)
{
    return stage < stage::NAME_NONE;
}

bool IsStageKind(u32 kind, u8 stage)
{
    return stage::IsKind(kind, static_cast<stage::Name>(stage));
}

// a place whose field is in memory
bool HasField(u8 stage)
{
    return IsStage(stage) && stage::GetField(GetFieldName(static_cast<stage::Name>(stage))) != NULL;
}

// --- actions

bool IsActionPossible(u8 stage, u8 action, const PlayerActionData& data)
{
    if (!IsStage(stage) || action >= PLAYER_ACTION_NUM) {
        return false;
    }
    if (action == PLAYER_ACTION_BOAT_SIT_DOWN && data.data[0] >= BOAT_SEAT_NUM) {
        return false;
    }
    if (!IsStageKind(stage::KIND_INDOOR, stage)) {
        return true;
    }
    // there are no holes and boats in rooms
    const bool isHole = action >= PLAYER_ACTION_BEGIN_FALL_IN_HOLE && action <= PLAYER_ACTION_EXIT_HOLE;
    const bool isBoat = action == PLAYER_ACTION_SIT_BOAT ||
                        (action >= PLAYER_ACTION_BOAT_SIT_PREPARE && action <= PLAYER_ACTION_BOAT_GET_UP);
    return !isHole && !isBoat;
}

// Removes the item at offset if it is bad. false: it was
bool CheckActionItem(PlayerActionData* data, u32 offset, bool isWorn, bool isOutdoors)
{
    SvFgNameData* item = reinterpret_cast<SvFgNameData*>(&data->data[offset]);
    if (isWorn ? itemcheck::IsKnown(*item) : itemcheck::IsPlaceable(*item, isOutdoors)) {
        return true;
    }
    itemcheck::Remove(item);
    return false;
}

// Removes the bad items of an action. false: there were some
bool CheckActionItems(u8 stage, u8 action, PlayerActionData* data)
{
    const bool isOutdoors = !IsStageKind(stage::KIND_INDOOR, stage);
    bool isGood = true;
    if (action == PLAYER_ACTION_CHANGE_OUTFIT) {
        const u32 num = data->data[OUTFIT_ITEM_NUM_OFFSET] >> 3 & 3;
        for (u32 i = 0; i < num; i++) {
            isGood &= CheckActionItem(data, i * OUTFIT_ITEM_DISTANCE, true, isOutdoors);
        }
        return isGood;
    }
    for (const ActionItems& items : ACTION_ITEMS) {
        if (items.action != action) {
            continue;
        }
        for (s8 offset : items.offsets) {
            if (offset >= 0) {
                isGood &= CheckActionItem(data, offset, items.isWorn, isOutdoors);
            }
        }
    }
    return isGood;
}

// --- states

u8* GetState(u32 id)
{
    return netgame::NetGameMgr::s_pInstance->m_PacketQueue.m_pReceiveStateBuffer + netgame::PacketQueue::s_StateOffsets[id];
}

// the last values of a player in what has arrived (NULL: none)
struct PlayerValues
{
    PlayerNetState* state;
    PlayerActionData* action;
};

// the player keeps what the game already has
void KeepPlayer(const PlayerValues& values, u32 player)
{
    if (values.state != NULL) {
        *values.state = *reinterpret_cast<PlayerNetState*>(GetState(netgame::STATE_PLAYER_FIRST + player));
    }
    if (values.action != NULL) {
        *values.action = *reinterpret_cast<PlayerActionData*>(GetState(netgame::STATE_PLAYER_ACTION_FIRST + player));
    }
}

void CheckPlayer(const PlayerValues& values, u32 player)
{
    if (values.state == NULL && values.action == NULL) {
        return;
    }
    if (player == GetMyPlayerNo()) {
        // nobody else moves the own player
        if (IsActionCheckOn()) {
            KeepPlayer(values, player);
        }
        return;
    }
    const PlayerNetState state =
        values.state != NULL ? *values.state
                             : *reinterpret_cast<PlayerNetState*>(GetState(netgame::STATE_PLAYER_FIRST + player));
    PlayerActionData action =
        values.action != NULL ? *values.action
                              : *reinterpret_cast<PlayerActionData*>(GetState(netgame::STATE_PLAYER_ACTION_FIRST + player));
    if (IsActionCheckOn() && state.stage != PlayerNetState::STAGE_NOT_SET &&
        !IsActionPossible(state.stage, state.action, action)) {
        KeepPlayer(values, player);
        return;
    }
    if (!IsItemCheckOn() || !IsStage(state.stage) || CheckActionItems(state.stage, state.action, &action)) {
        return;
    }
    if (values.action != NULL) {
        *values.action = action;
    } else {
        // the item came earlier, while it did not belong to an action
        KeepPlayer(values, player);
    }
}

// the size up to the first value that is not right
u32 CheckStates(u8* data, u32 size)
{
    PlayerValues players[netgame::PLAYER_NO_MAX] = {};
    u32 offset = 0;
    while (offset < size) {
        const u32 id = data[offset];
        if (id >= netgame::STATE_NUM || offset + 1 + netgame::PacketQueue::s_StateSizes[id] > size) {
            break;
        }
        u8* value = &data[offset + 1];
        if (id - netgame::STATE_PLAYER_FIRST < netgame::PLAYER_NO_MAX) {
            players[id - netgame::STATE_PLAYER_FIRST].state = reinterpret_cast<PlayerNetState*>(value);
        } else if (id - netgame::STATE_PLAYER_ACTION_FIRST < netgame::PLAYER_NO_MAX) {
            players[id - netgame::STATE_PLAYER_ACTION_FIRST].action = reinterpret_cast<PlayerActionData*>(value);
        }
        offset += 1 + netgame::PacketQueue::s_StateSizes[id];
    }
    if (netgame::NetGameMgr::s_pInstance->m_PacketQueue.m_pReceiveStateBuffer != NULL) {
        for (u32 i = 0; i < netgame::PLAYER_NO_MAX; i++) {
            CheckPlayer(players[i], i);
        }
    }
    return offset;
}

// --- packets

// whether the game has room for num changes of units
bool ReservePlaces(u32 num)
{
    u32 used = s_PlaceNums[0] + s_PlaceNums[1] + num;
    for (const fgobj::PlaceAction& action : fgobj::s_PlaceActions) {
        used += action.state != 0;
    }
    if (used > fgobj::PLACE_ACTION_NUM) {
        return false;
    }
    s_PlaceNums[0] += num;
    return true;
}

bool IsRoomItem(const SvFgNameData& item)
{
    return itemcheck::IsSlot(item) || itemcheck::IsKnown(item);
}

bool IsFieldItem(const SvFgNameData& item, u8 stage)
{
    if (IsStageKind(stage::KIND_INDOOR, stage)) {
        return IsRoomItem(item);
    }
    return itemcheck::IsSlot(item) || itemcheck::IsPlaceable(item, true);
}

bool IsDesign(u16 id)
{
    if ((id >> 8 & 0xF) == DESIGN_KIND_STAND && (id & 0xF) >= DESIGN_STAND_NUM) {
        return false;
    }
    return reinterpret_cast<uptr>(GetDesign(id)) >= ADDRESS_MIN;
}

template <typename T>
const T& As(const u8* data)
{
    return *reinterpret_cast<const T*>(data);
}

// how large the data of a packet has to be at least
u32 GetSizeMin(u8 id)
{
    switch (id) {
    case netgame::PACKET_PLAYER_STAGE:
        return sizeof(netgame::PlayerStagePacket);
    case netgame::PACKET_PLAYER_STATE_0 ... netgame::PACKET_PLAYER_STATE_3:
        return sizeof(PlayerState);
    case netgame::PACKET_PLAYER_MII:
        return sizeof(SvPlayerMii);
    case netgame::PACKET_FGOBJ:
        return sizeof(netgame::FgobjPacket);
    case netgame::PACKET_FISH_OWNERSHIP:
        return sizeof(netgame::FishOwnershipPacket);
    case netgame::PACKET_SHOW:
        return sizeof(netgame::ShowPacket);
    case netgame::PACKET_COCKROACH_GONE:
        return sizeof(netgame::CockroachGonePacket);
    case netgame::PACKET_SHOP_ITEM_BOUGHT:
        return sizeof(netgame::ShopItemBoughtPacket);
    case netgame::PACKET_TOUR_SCORE:
        return sizeof(netgame::TourScorePacket);
    case netgame::PACKET_LAMP:
        return sizeof(netgame::LampPacket);
    case netgame::PACKET_TRAMPLE:
    case netgame::PACKET_DIRECT_PLACE:
        return sizeof(netgame::TramplePacket);
    case netgame::PACKET_WATER:
        return sizeof(netgame::WaterPacket);
    case netgame::PACKET_TOWN_MAIL:
        return sizeof(SvMail);
    case netgame::PACKET_ITEM_ON_FTR:
        return 5;
    case netgame::PACKET_FTR_PLACE:
        return 8;
    case netgame::PACKET_FTR_REMOVE:
        return 6;
    case netgame::PACKET_FTR_MUSIC_STATE:
        return sizeof(netgame::FtrMusicStatePacket);
    case netgame::PACKET_ROOM_MUSIC_START:
        return sizeof(netgame::RoomMusicStartPacket);
    case netgame::PACKET_ROOM_MUSIC_TIME:
        return sizeof(netgame::RoomMusicTimePacket);
    case netgame::PACKET_ROOM_PLAYLIST:
        return sizeof(netgame::RoomPlaylistPacket);
    case netgame::PACKET_ROOM_MUSIC:
    case netgame::PACKET_FTR_SWITCH_ON:
        return sizeof(netgame::RoomMusicPacket);
    case netgame::PACKET_ORGEL_SPOT:
        return sizeof(netgame::OrgelSpotPacket);
    case netgame::PACKET_MANNEQUIN_OUTFIT:
        return sizeof(netgame::MannequinOutfitPacket);
    case netgame::PACKET_DESIGN:
        return sizeof(netgame::DesignPacket);
    case netgame::PACKET_ROOM_WALLPAPER:
    case netgame::PACKET_ROOM_FLOORING:
        return 6;
    case netgame::PACKET_UNKNOWN_122:
    case netgame::PACKET_BOARD_REMOVE:
        return 4;
    default:
        return 0;
    }
}

// places, numbers and sizes. stage: where the sender is
bool IsDataPossible(u8 id, const u8* data, u32 size, u8 stage)
{
    if (size < GetSizeMin(id)) {
        return false;
    }
    switch (id) {
    case netgame::PACKET_PLAYER_STAGE:
        // (NAME_NONE: the player is between two places)
        return !As<netgame::PlayerStagePacket>(data).hasStage || As<netgame::PlayerStagePacket>(data).stage <= stage::NAME_NONE;
    case netgame::PACKET_FGOBJ: {
        const netgame::FgobjPacket& packet = As<netgame::FgobjPacket>(data);
        if (!HasField(packet.stage)) {
            return false;
        }
        switch (packet.action) {
        case netgame::FgobjPacket::ACTION_HANDLE_REQUEST:
            return ReservePlaces(REQUEST_PLACE_NUM);
        case netgame::FgobjPacket::ACTION_PLACE:
        case netgame::FgobjPacket::ACTION_CONFIRM_PENDING_REQUEST:
        case netgame::FgobjPacket::ACTION_PLACE_AND_SEND:
            return ReservePlaces(1);
        default:
            return true;
        }
    }
    case netgame::PACKET_FISH_OWNERSHIP:
        return As<netgame::FishOwnershipPacket>(data).index < netgame::FishOwnershipPacket::FISH_NUM;
    case netgame::PACKET_SHOW:
        return As<netgame::ShowPacket>(data).id < netgame::ShowPacket::INSECT_FISH_NUM;
    case netgame::PACKET_COCKROACH_GONE:
        return IsStage(stage) && IsStageKind(stage::KIND_PLAYER_HOUSE, stage) &&
               As<netgame::CockroachGonePacket>(data).index < netgame::CockroachGonePacket::COCKROACH_NUM;
    case netgame::PACKET_SHOP_ITEM_BOUGHT:
        return IsStage(As<netgame::ShopItemBoughtPacket>(data).stage);
    case netgame::PACKET_TOUR_SCORE:
        return TourResult::s_pInstance != NULL && As<netgame::TourScorePacket>(data).player < netgame::PLAYER_NO_MAX;
    case netgame::PACKET_TOUR_FINISHED:
        return TourResult::s_pInstance != NULL;
    case netgame::PACKET_TOUR_HUT_MARKED:
        return TourResult::s_pInstance != NULL && stage >= stage::NAME_ISLAND_HUT_0 && stage <= stage::NAME_ISLAND_HUT_9;
    case netgame::PACKET_LAMP:
        return IsStage(stage) && As<netgame::LampPacket>(data).index < netgame::LampPacket::LAMP_NUM;
    case netgame::PACKET_TRAMPLE:
    case netgame::PACKET_DIRECT_PLACE:
        return HasField(As<netgame::TramplePacket>(data).stage);
    case netgame::PACKET_WATER:
        return As<netgame::WaterPacket>(data).stage == stage::NAME_NONE || HasField(As<netgame::WaterPacket>(data).stage);
    case netgame::PACKET_ITEM_ON_FTR:
    case netgame::PACKET_FTR_PLACE:
    case netgame::PACKET_FTR_REMOVE:
        return HasField(stage);
    case netgame::PACKET_FTR_MUSIC_STATE:
        return IsStage(As<netgame::FtrMusicStatePacket>(data).stage);
    case netgame::PACKET_ROOM_MUSIC_START:
        return IsStage(As<netgame::RoomMusicStartPacket>(data).stage);
    case netgame::PACKET_ROOM_MUSIC_TIME:
        return IsStage(As<netgame::RoomMusicTimePacket>(data).stage);
    case netgame::PACKET_ROOM_PLAYLIST:
        return IsStage(As<netgame::RoomPlaylistPacket>(data).stage);
    case netgame::PACKET_ROOM_MUSIC:
    case netgame::PACKET_FTR_SWITCH_ON:
        return IsStage(As<netgame::RoomMusicPacket>(data).stage);
    case netgame::PACKET_ORGEL_SPOT:
        return IsStage(As<netgame::OrgelSpotPacket>(data).stage);
    case netgame::PACKET_MANNEQUIN_OUTFIT:
        return As<netgame::MannequinOutfitPacket>(data).index < netgame::MannequinOutfitPacket::MANNEQUIN_NUM;
    case netgame::PACKET_DESIGN: {
        const netgame::DesignPacket& packet = As<netgame::DesignPacket>(data);
        // (without swapping, the reset uses only the second one)
        const bool isReset = (packet.second & (netgame::DesignPacket::FLAG_SWAP | netgame::DesignPacket::FLAG_RESET)) ==
                             netgame::DesignPacket::FLAG_RESET;
        return IsDesign(packet.second & netgame::DesignPacket::ID_MASK) && (isReset || IsDesign(packet.first));
    }
    case netgame::PACKET_ROOM_WALLPAPER:
    case netgame::PACKET_ROOM_FLOORING:
    case netgame::PACKET_UNKNOWN_122:
        return IsStage(stage);
    case netgame::PACKET_BOARD_MESSAGE:
    case netgame::PACKET_BOARD_REMOVE:
        return size <= sizeof(SvBulletinBoardMessage);
    default:
        return true;
    }
}

// the items of a packet. A letter only loses its item.
bool CheckItems(u8 id, u8* data, u32 size, u8 stage)
{
    if (size < GetSizeMin(id)) {
        return true;
    }
    switch (id) {
    case netgame::PACKET_FGOBJ: {
        const netgame::FgobjPacket& packet = As<netgame::FgobjPacket>(data);
        // (replace lies there already, so it only has to be known)
        return !IsStage(packet.stage) ||
               ((IsRoomItem(packet.replace) || IsFieldItem(packet.replace, packet.stage)) &&
                IsFieldItem(packet.fg1, packet.stage) && IsFieldItem(packet.fg2, packet.stage));
    }
    case netgame::PACKET_DIRECT_PLACE: {
        const netgame::TramplePacket& packet = As<netgame::TramplePacket>(data);
        return !IsStage(packet.stage) || IsFieldItem(packet.item, packet.stage);
    }
    case netgame::PACKET_SHOP_ITEM_BOUGHT:
        return itemcheck::IsKnown(As<netgame::ShopItemBoughtPacket>(data).item);
    case netgame::PACKET_TOUR_SCORE:
        return itemcheck::IsKnown(As<netgame::TourScorePacket>(data).item);
    case netgame::PACKET_ITEM_ON_FTR:
    case netgame::PACKET_FTR_PLACE:
    case netgame::PACKET_ROOM_WALLPAPER:
    case netgame::PACKET_ROOM_FLOORING:
    case netgame::PACKET_UNKNOWN_122:
        return IsRoomItem(As<SvFgNameData>(data));
    case netgame::PACKET_MANNEQUIN_OUTFIT:
        for (const SvFgNameData& item : As<netgame::MannequinOutfitPacket>(data).items) {
            if (!itemcheck::IsKnown(item)) {
                return false;
            }
        }
        return true;
    case netgame::PACKET_TOWN_MAIL:
        itemcheck::Clean(&reinterpret_cast<SvMail*>(data)->attachedItem, 1, false);
        return true;
    default:
        return true;
    }
}

// the action of a player in a packet. A bad item goes away.
bool CheckPlayerState(u8* data, u32 size, u8 stage)
{
    if (size < sizeof(PlayerState)) {
        return !IsActionCheckOn();
    }
    PlayerState* state = reinterpret_cast<PlayerState*>(data);
    if (IsActionCheckOn() && !IsActionPossible(stage, state->state.action, state->action)) {
        return false;
    }
    if (IsItemCheckOn() && IsStage(stage)) {
        CheckActionItems(stage, state->state.action, &state->action);
    }
    return true;
}

bool CheckPacket(const netgame::PacketHeader& header, u8* data)
{
    const u32 size = header.GetSize();
    // (the own packets do not come back)
    if (header.sender == GetMyPlayerNo() && (IsActionCheckOn() || IsDataCheckOn())) {
        return false;
    }
    if (header.id >= netgame::PACKET_PLAYER_STATE_0 && header.id <= netgame::PACKET_PLAYER_STATE_3 &&
        !CheckPlayerState(data, size, header.stage)) {
        return false;
    }
    if (IsItemCheckOn() && !CheckItems(header.id, data, size, header.stage)) {
        return false;
    }
    if (!IsDataCheckOn()) {
        return true;
    }
    if (!IsDataPossible(header.id, data, size, header.stage)) {
        return false;
    }
    if (header.id == netgame::PACKET_PLAYER_MII) {
        miicheck::Clean(reinterpret_cast<SvPlayerMii*>(data));
    }
    return true;
}

// the size up to the first packet that is cut off
u32 CheckPackets(u8* data, u32 size)
{
    u32 offset = 0;
    while (offset + sizeof(netgame::PacketHeader) <= size) {
        netgame::PacketHeader* header = reinterpret_cast<netgame::PacketHeader*>(&data[offset]);
        const u32 next = offset + sizeof(netgame::PacketHeader) + header->GetSize();
        if (header->id >= netgame::PACKET_NUM || next > size) {
            break;
        }
        if (!CheckPacket(*header, &data[offset + sizeof(netgame::PacketHeader)])) {
            header->id = netgame::PACKET_UNKNOWN_0;
        }
        offset = next;
    }
    return offset;
}
} // namespace

void Check(u8* data, u32 size)
{
    netgame::BatchHeader* header = reinterpret_cast<netgame::BatchHeader*>(data);
    u8* states = data + sizeof(netgame::BatchHeader);
    const u32 rest = size - sizeof(netgame::BatchHeader);
    if (header->stateSize + header->packetSize > rest) {
        header->stateSize = 0;
        header->packetSize = 0;
        return;
    }
    const u32 stateSize = CheckStates(states, header->stateSize);
    if (stateSize != header->stateSize) {
        // (the packets behind them would move)
        header->stateSize = stateSize;
        header->packetSize = 0;
        return;
    }
    header->packetSize = CheckPackets(states + stateSize, header->packetSize);
}

void CheckStateBuffer(u8* states)
{
    for (u32 i = 0; i < netgame::PLAYER_NO_MAX; i++) {
        PlayerNetState* state = reinterpret_cast<PlayerNetState*>(
            states + netgame::PacketQueue::s_StateOffsets[netgame::STATE_PLAYER_FIRST + i]);
        PlayerActionData* action = reinterpret_cast<PlayerActionData*>(
            states + netgame::PacketQueue::s_StateOffsets[netgame::STATE_PLAYER_ACTION_FIRST + i]);
        if (state->stage == PlayerNetState::STAGE_NOT_SET) {
            continue;
        }
        if (IsActionCheckOn() && !IsActionPossible(state->stage, state->action, *action)) {
            // (as if the player had not sent anything yet)
            state->stage = PlayerNetState::STAGE_NOT_SET;
        } else if (IsItemCheckOn() && IsStage(state->stage)) {
            CheckActionItems(state->stage, state->action, action);
        }
    }
}

void Update()
{
    s_PlaceNums[1] = s_PlaceNums[0];
    s_PlaceNums[0] = 0;
}
} // namespace packetcheck
