#pragma once

#include "types.h"
#include "Sv/dSvFgName.h"

// What the consoles send to each other. All of it can lie at any address, so the structures are packed.
namespace netgame {
// the packets (only those that are used are here)
enum PacketId : u8
{
    PACKET_UNKNOWN_0 = 0,     // (the game does nothing with it)
    PACKET_PLAYER_STAGE = 1,
    PACKET_PLAYER_STATE_0 = 51,
    PACKET_PLAYER_STATE_3 = 54,
    PACKET_PLAYER_MII = 55, // SvPlayerMii
    PACKET_FGOBJ = 58,
    PACKET_FISH_OWNERSHIP = 60,
    PACKET_SHOW = 61,
    PACKET_COCKROACH_GONE = 62,
    PACKET_SHOP_ITEM_BOUGHT = 66,
    PACKET_TOUR_SCORE = 67,
    PACKET_TOUR_FINISHED = 68,
    PACKET_TOUR_HUT_MARKED = 69,
    PACKET_LAMP = 70,
    PACKET_TRAMPLE = 71,
    PACKET_WATER = 73,
    PACKET_TOWN_MAIL = 74, // SvMail
    PACKET_ITEM_ON_FTR = 78,
    PACKET_FTR_PLACE = 79,
    PACKET_FTR_REMOVE = 80,
    PACKET_FTR_MUSIC_STATE = 81,
    PACKET_ROOM_MUSIC_START = 82,
    PACKET_ROOM_MUSIC_TIME = 83,
    PACKET_ROOM_PLAYLIST = 85,
    PACKET_ROOM_MUSIC = 86,
    PACKET_ORGEL_SPOT = 87,
    PACKET_FTR_SWITCH_ON = 92,
    PACKET_MANNEQUIN_OUTFIT = 105,
    PACKET_DESIGN = 109,
    PACKET_ROOM_WALLPAPER = 120,
    PACKET_ROOM_FLOORING = 121,
    PACKET_UNKNOWN_122 = 122, // an item for a stage
    PACKET_BOARD_MESSAGE = 129, // SvBulletinBoardMessage
    PACKET_BOARD_REMOVE = 130,  // the index; a guest sends it with the size of a message
    PACKET_DIRECT_PLACE = 131,

    PACKET_NUM = 133,
};

// the packets of the network itself (only those that are used are here)
enum SystemPacketId : u8
{
    SYSTEM_PACKET_TOWN_DATA = 6, // the player data of a guest
    SYSTEM_PACKET_CLOCK = 9,
    SYSTEM_PACKET_PLAYER_DATA = 11,
    SYSTEM_PACKET_SAVE_DATA = 12, // a part of the town of the host
    SYSTEM_PACKET_ENTRY_START = 13,
    SYSTEM_PACKET_RANDOM_MATCH_DATA = 14, // the host and the island
    SYSTEM_PACKET_STAGES = 15,
    SYSTEM_PACKET_ISLAND_DATA = 25,

    SYSTEM_PACKET_NONE = 31, // (there is none: the game counts it as one that has arrived and does nothing)
};

// the states: values that a console keeps for the others
enum StateId : u8
{
    STATE_PLAYER_FIRST = 1,        // PlayerNetState of player 0
    STATE_PLAYER_ACTION_FIRST = 5, // PlayerActionData of player 0

    STATE_NUM = 150,
};

#pragma pack(push, 1)
// the begin of all that arrives
struct PacketHead
{
    u8 handled : 2;
    u8 isSystem : 1;
    u8 kind : 5; // SystemPacketId
    u8 counter;
};
ASSERT_SIZE(PacketHead, 0x2);

// what follows without isSystem: the sizes, states (StateId, value), then packets (PacketHeader, data)
struct BatchHeader
{
    u16 stateSize;
    u16 packetSize;
};
ASSERT_SIZE(BatchHeader, 0x4);

struct PacketHeader
{
    u32 GetSize() const { return sizeLow | sizeMid << 8 | sizeHigh << 16; }

    u8 id; // PacketId
    u8 sizeLow;
    u8 sizeMid;
    u8 sizeHigh : 2;
    u8 target : 3;
    u8 unk_0x3_5 : 3;
    u8 stage;
    u8 sender : 2;
    u8 unk_0x5_2 : 6;
};
ASSERT_SIZE(PacketHeader, 0x6);

// --- the data of the packets
struct PlayerStagePacket
{
    u16 player : 2;
    u16 hasStage : 1;
    u16 stage : 8;
    u16 unk_0xB : 5;
};
ASSERT_SIZE(PlayerStagePacket, 0x2);

struct FgobjPacket
{
    enum Action
    {
        ACTION_HANDLE_REQUEST = 0, // to the host
        ACTION_PLACE = 3,
        ACTION_CONFIRM_PENDING_REQUEST = 6, // to the host
        ACTION_PLACE_AND_SEND = 7,
    };

    SvFgNameData replace;
    SvFgNameData fg1;
    SvFgNameData fg2;
    u8 unk_0xC;
    u8 requestIndex : 2;
    u8 action : 4;
    u8 unk_0xD_6 : 2;
    u8 unk_0xE[4];
    u8 stage;
    u8 unk_0x13[3];
};
ASSERT_SIZE(FgobjPacket, 0x16);

struct FishOwnershipPacket
{
    static const u32 FISH_NUM = 8;

    u8 index;
    u8 unk_0x1;
};
ASSERT_SIZE(FishOwnershipPacket, 0x2);

struct ShowPacket
{
    static const u32 INSECT_FISH_NUM = 107;

    u32 cmd : 2;
    u32 id : 7;
    u32 position : 23;
};
ASSERT_SIZE(ShowPacket, 0x4);

struct CockroachGonePacket
{
    static const u32 COCKROACH_NUM = 48;

    u8 index;
};

struct ShopItemBoughtPacket
{
    u8 unk_0x0[6];
    u8 stage;
    u8 saveNo;
    SvFgNameData item;
};
ASSERT_SIZE(ShopItemBoughtPacket, 0xC);

struct TourScorePacket
{
    SvFgNameData item;
    s32 score;
    u8 player; // PlayerNo
    u8 pad_0x9[3];
};
ASSERT_SIZE(TourScorePacket, 0xC);

struct LampPacket
{
    static const u32 LAMP_NUM = 12;

    u8 unk_0x0;
    u8 index : 7;
    u8 isOn : 1;
};
ASSERT_SIZE(LampPacket, 0x2);

// The unit is empty when the item is still there, at once and on all consoles (the game does it with trampled flowers).
// Also an item that is placed directly
struct TramplePacket
{
    // what the game does when it gets the packet
    void Process();

    SvFgNameData item;
    u8 stage;
    u8 x;
    u8 z;
    u8 unk_0x7;
};
ASSERT_SIZE(TramplePacket, 0x8);

struct WaterPacket
{
    u8 stage;
    u8 unk_0x1[5];
};
ASSERT_SIZE(WaterPacket, 0x6);

struct FtrMusicStatePacket
{
    u8 unk_0x0[9];
    u8 stage;
    u8 unk_0xA[6];
};
ASSERT_SIZE(FtrMusicStatePacket, 0x10);

struct RoomMusicStartPacket
{
    u8 unk_0x0[0x10];
    u8 stage;
    u8 unk_0x11[7];
};
ASSERT_SIZE(RoomMusicStartPacket, 0x18);

struct RoomMusicTimePacket
{
    u8 unk_0x0[8];
    u8 stage;
    u8 unk_0x9[7];
};
ASSERT_SIZE(RoomMusicTimePacket, 0x10);

struct RoomPlaylistPacket
{
    u8 unk_0x0[8];
    u8 stage;
    u8 unk_0x9;
};
ASSERT_SIZE(RoomPlaylistPacket, 0xA);

struct OrgelSpotPacket
{
    u8 unk_0x0[0xD];
    u8 stage;
    u8 unk_0xE[2];
};
ASSERT_SIZE(OrgelSpotPacket, 0x10);

// (three bytes, the first one is the stage)
struct RoomMusicPacket
{
    u8 stage;
    u8 unk_0x1[2];
};
ASSERT_SIZE(RoomMusicPacket, 0x3);

struct MannequinOutfitPacket
{
    static const u32 MANNEQUIN_NUM = 4;

    SvFgNameData items[6];
    u8 index;
    u8 pad_0x19;
};
ASSERT_SIZE(MannequinOutfitPacket, 0x1A);

struct DesignPacket
{
    static const u16 FLAG_SWAP = 0x8000;
    static const u16 FLAG_RESET = 0x4000;
    static const u16 ID_MASK = 0xFFF;

    u16 first;
    u16 second; // with the flags
};
ASSERT_SIZE(DesignPacket, 0x4);
#pragma pack(pop)

// the queue of the packets (cut off, only what is used is named)
class PacketQueue
{
public:
    PacketQueue() = delete;

    static const u32 STATE_BUFFER_SIZE = 0x813;

    static const u32 s_StateSizes[STATE_NUM];
    static const u32 s_StateOffsets[STATE_NUM]; // in m_pReceiveStateBuffer

    u8 unk_0x0[0xC];
    u8* m_pReceiveStateBuffer;
};
ASSERT_SIZE(PacketQueue, 0x10);
} // namespace netgame
