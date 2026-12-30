#pragma once

#include "types.h"
#include "netgame/netgame_Api.h"
#include "Sv/dSvFgName.h"
#include "Sv/dSvMyDesign.h"
#include "Sv/dSvPlayerInventory.h"

#pragma pack(push, 1)
// a player and their town
struct SvPersonalId
{
    // a player and a town are set
    bool IsValid() const;

    /* 0x0000 */ u8 data[0x2E];
};
ASSERT_SIZE(SvPersonalId, 0x2E);

// what has happened to a player (cut off, only what is used is named)
struct SvPlayerFlags
{
    /* 0x0000.0 */ u8 unk_0x0_0 : 4;
    /* 0x0000.4 */ u8 playerSetNameAndTownName : 1;
    /* 0x0000.5 */ u8 unk_0x0_5 : 3;
    /* 0x0001.0 */ u8 unk_0x1_0 : 1;
    // the introduction is over: set as soon as the mayor has planted the tree at the event plaza, still on the first day
    /* 0x0001.1 */ u8 finishedIntroduction : 1;
    /* 0x0001.2 */ u8 unk_0x1_2 : 6;
    /* 0x0002 */ u8 unk_0x2[2];
    /* 0x0004.0 */ u8 unk_0x4_0 : 4;
    /* 0x0004.4 */ u8 tomNookDownFirstPayment : 1; // the house is ordered
    /* 0x0004.5 */ u8 unk_0x4_5 : 3;
    /* 0x0005 */ u8 unk_0x5[8];
    // the development permit, the steps in the order of the game: Introduction, Finished (sent in), Approval (on the next
    // day), ApprovalArrived, mayorJobIntroduction
    /* 0x000D.0 */ u8 permitApprovalArrived : 1;
    /* 0x000D.1 */ u8 mayorJobIntroduction : 1; // the chair of the mayor offers public works and ordinances
    /* 0x000D.2 */ u8 permitApproval : 1;
    /* 0x000D.3 */ u8 permitIntroduction : 1;
    /* 0x000D.4 */ u8 unk_0xD_4 : 4;
    /* 0x000E.0 */ u8 unk_0xE_0 : 3;
    /* 0x000E.3 */ u8 permitFinished : 1;
    /* 0x000E.4 */ u8 unk_0xE_4 : 4;
    /* 0x000F */ u8 unk_0xF[0xA];
    /* 0x0019.0 */ u8 unk_0x19_0 : 7;
    /* 0x0019.7 */ u8 knowsPermitRequirements : 1;
    /* 0x001A.0 */ u8 tomNookToldYouFirstPayment : 1;
    /* 0x001A.1 */ u8 unk_0x1A_1 : 7;
    /* 0x001B */ u8 unk_0x1B[0x10];
    /* 0x002B.0 */ u8 unk_0x2B_0 : 7;
    /* 0x002B.7 */ u8 isTownUpdateDue : 1; // the town gets what the update of the game adds (no villagers and no new day until then)
    /* 0x002C */ u8 unk_0x2C[3];
    /* 0x002F.0 */ u8 unk_0x2F_0 : 6;
    /* 0x002F.6 */ u8 canUseCensusMenu : 1; // the TPC has the page of the census (the game never sets it)
    /* 0x002F.7 */ u8 unk_0x2F_7 : 1;
};
ASSERT_SIZE(SvPlayerFlags, 0x30);

// what has happened to a player today: the day change clears all of it (only what is used is named)
struct SvPlayerDayFlags
{
    /* 0x0000 */ u8 unk_0x0[8];
    /* 0x0008.0 */ u8 unk_0x8_0 : 1;
    // the introduction: Isabelle at the desk only talks about moving in
    /* 0x0008.1 */ u8 finishedIntroductionToday : 1;
    /* 0x0008.2 */ u8 unk_0x8_2 : 6;
    /* 0x0009 */ u8 unk_0x9[3];
    /* 0x000C.0 */ u8 unk_0xC_0 : 4;
    // SvPlayer::UpdateDebt sets it: the game says that the debt is 0, because the work is only done on the next day
    /* 0x000C.4 */ u8 isDebtNew : 1;
    /* 0x000C.5 */ u8 unk_0xC_5 : 3;
};
ASSERT_SIZE(SvPlayerDayFlags, 0xD);

// the face of a player
struct SvPlayerMii
{
    static const u8 MII_NONE = 0;
    static const u8 MII_OPEN = 1;
    static const u8 MII_ENCRYPTED = 2; // as it is sent

    /* 0x0000 */ u8 data[0xA8];
    /* 0x00A8 */ u8 hasMii;
};
ASSERT_SIZE(SvPlayerMii, 0xA9);

// the clothes of a mannequin
struct SvMannequin
{
    static const u32 PART_NUM = 6;

    /* 0x0000 */ SvFgNameData parts[PART_NUM];
};
ASSERT_SIZE(SvMannequin, 0x18);

// (only what is used is named)
struct SvPlayer
{
    static const u32 OUTFIT_NUM = 8;
    static const u32 OUTFIT_HELD_ITEM = 7; // what is in the hand
    static const u32 MANNEQUIN_NUM = 4;
    static const u32 BADGE_NUM = 24;
    static const u8 BADGE_LEVEL_MAX = 3; // gold

    SvPlayer() = delete;

    // the debt of the next size of a room (SvRoomIndex)
    void UpdateDebt(u32 room);

    /* 0x0000 */ u8 unk_0x0[0xA];
    /* 0x000A */ SvFgNameData outfit[OUTFIT_NUM];
    /* 0x002A */ u8 unk_0x2A[2];
    /* 0x002C */ SvPlayerDesigns designs;
    /* 0x5498 */ SvPlayerMii playerMii;
    /* 0x5541 */ u8 unk_0x5541[3];
    /* 0x5544 */ SvMannequin mannequins[MANNEQUIN_NUM];
    /* 0x55A4 */ u8 unk_0x55A4[2];
    /* 0x55A6 */ SvPersonalId playerInfo;
    /* 0x55D4 */ u8 unk_0x55D4[0xC8];
    /* 0x569C */ u8 badgeLevels[BADGE_NUM]; // 0: none
    /* 0x56B4 */ u8 unk_0x56B4[0x4C];
    /* 0x5700 */ SvPlayerFlags playerFlags;
    /* 0x5730 */ u8 unk_0x5730[0x145C];
    /* 0x6B8C */ SvEncValue bankAmount; // the savings
    /* 0x6B94 */ u8 unk_0x6B94[8];
    /* 0x6B9C */ SvEncValue medalAmount;
    /* 0x6BA4 */ u8 unk_0x6BA4[0x2C];
    /* 0x6BD0 */ SvPlayerInventory inventory;
    /* 0x6C20 */ u8 unk_0x6C20[0x2E8];
    /* 0x6F08 */ SvEncValue pocketMoney; // the wallet
    /* 0x6F10 */ u8 unk_0x6F10[0x1E0C];
    /* 0x8D1C */ SvEncValue meowCoupons; // without those the game still has to add
    /* 0x8D24 */ u8 unk_0x8D24[0x253];
    /* 0x8F77 */ SvPlayerDayFlags dayFlags;
    /* 0x8F84 */ u8 unk_0x8F84[0x14F6];
    /* 0xA47A */ SvFgName townFruit; // the fruit of the own town
    /* 0xA47E */ u16 pad_0xA47E;
};
#pragma pack(pop)
ASSERT_SIZE(SvPlayer, 0xA480);
static_assert(offsetof(SvPlayer, designs) == 0x2C);
static_assert(offsetof(SvPlayer, playerMii) == 0x5498);
static_assert(offsetof(SvPlayer, mannequins) == 0x5544);
static_assert(offsetof(SvPlayer, badgeLevels) == 0x569C);
static_assert(offsetof(SvPlayer, playerFlags) == 0x5700);
static_assert(offsetof(SvPlayer, bankAmount) == 0x6B8C);
static_assert(offsetof(SvPlayer, medalAmount) == 0x6B9C);
static_assert(offsetof(SvPlayer, inventory) == 0x6BD0);
static_assert(offsetof(SvPlayer, pocketMoney) == 0x6F08);
static_assert(offsetof(SvPlayer, meowCoupons) == 0x8D1C);
static_assert(offsetof(SvPlayer, dayFlags) == 0x8F77);
static_assert(offsetof(SvPlayer, townFruit) == 0xA47A);

// the player of this console (NULL: none)
SvPlayer* SvGetCurrentPlayer();
// whose designs, houses ... a player has: 0..3 the players of the town
u8 SvGetPlayerSaveNo(netgame::PlayerNo player);
// The approval of the citizens, up to 100 points (50 before knowsPermitRequirements). false: nothing changed, e.g. because
// the permit was sent in.
bool AddPermitPoints(SvPlayer* player, s32 points, bool isFromVillager);

// the four players of the town
struct SvPlayerData
{
    static const u32 PLAYER_NUM = 4;

    SvPlayer players[PLAYER_NUM];
};
ASSERT_SIZE(SvPlayerData, 0x29200);
