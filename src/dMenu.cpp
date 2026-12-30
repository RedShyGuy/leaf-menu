// The pages of the menu and what the framework needs to know of this project.

#include "common/dSettings.h"
#include "game/dClock.h"
#include "game/dFastText.h"
#include "game/dGameSpeed.h"
#include "items/dItemBuilder.h"
#include "items/dItemCatalog.h"
#include "items/dItemGround.h"
#include "items/dItemPlace.h"
#include "leaf/dPlugin.h"
#include "leaf/dUpdate.h"
#include "online/dFriendSession.h"
#include "player/dCensus.h"
#include "player/dMoney.h"
#include "player/dPermit.h"
#include "player/dPockets.h"
#include "player/dWalkOver.h"
#include "protection/dProtection.h"
#include "town/dDayChange.h"
#include "town/dFlowers.h"
#include "town/dFruit.h"
#include "town/dGrass.h"
#include "town/dGrassEditor.h"
#include "town/dShells.h"
#include "town/dShops.h"
#include "town/dTurnips.h"
#include "villagers/dMoving.h"

Settings g_Settings;

namespace {
const char* const FRUITS[] = {"Fruit_Apple", "Fruit_Orange", "Fruit_Pear", "Fruit_Peach", "Fruit_Cherry"};
const char* const SHAPES[] = {"Shape_Triangles", "Shape_Circles", "Shape_Squares"};

constexpr leaf::Entry MONEY_ENTRIES[] = {
    leaf::Number("Wallet", money::WALLET_MAX, money::GetWallet, money::SetWallet).Help("Wallet_Help"),
    leaf::Number("Savings", money::SAVINGS_MAX, money::GetSavings, money::SetSavings).Help("Savings_Help"),
    leaf::Number("Medals", money::MEDALS_MAX, money::GetMedals, money::SetMedals).Help("Medals_Help"),
    leaf::Number("Coupons", money::COUPONS_MAX, money::GetCoupons, money::SetCoupons).Help("Coupons_Help"),
};

constexpr leaf::Entry PLAYER_ENTRIES[] = {
    leaf::Switch("WalkOver", &g_Settings.isWalkingOver)
        .Help("WalkOver_Help")
        .EachFrame(walkover::Update)
        .OnChange(walkover::Change),
    leaf::Switch("StackItems", &g_Settings.areItemsStacked).Help("StackItems_Help"),
    leaf::Folder("Money", MONEY_ENTRIES).Help("Money_Help"),
    leaf::Switch("Census", &g_Settings.isCensusShown).Help("Census_Help"),
    leaf::Button("Permit", permit::Get).Verb("Permit_Get").Help("Permit_Help"),
};

constexpr leaf::Entry TOWN_ENTRIES[] = {
    leaf::OpenCatalog("Items", &itemcatalog::ITEMS).Help("Items_Help"),
    leaf::Switch("PlaceAnywhere", itemground::Get, itemground::Set).Help("PlaceAnywhere_Help"),
    leaf::OpenPainter("GrassEditor", &grasseditor::PAINTER).Help("GrassEditor_Help"),
    leaf::Switch("KeepGrass", &g_Settings.isGrassKept).Help("KeepGrass_Help"),
    leaf::Switch("KeepItems", &g_Settings.areItemsKept).Help("KeepItems_Help").EachFrame(shells::Update),
    leaf::Switch("KeepPlants", &g_Settings.arePlantsKept).Help("KeepPlants_Help"),
    leaf::Switch("KeepTreeSize", &g_Settings.isTreeSizeKept).Help("KeepTreeSize_Help"),
    leaf::Switch("KeepBushSize", &g_Settings.isBushSizeKept).Help("KeepBushSize_Help"),
    leaf::Switch("KeepFlowers", &g_Settings.areFlowersKept).Help("KeepFlowers_Help"),
    leaf::Switch("OpenShops", &g_Settings.areShopsOpen).Help("OpenShops_Help"),
    leaf::Number("TurnipPrice", turnips::PRICE_MAX, turnips::GetPrice, turnips::SetPrice).Help("TurnipPrice_Help"),
    leaf::Choice("LocalFruit", FRUITS, fruit::Get, fruit::Set).Help("LocalFruit_Help"),
    leaf::Choice("GrassShape", SHAPES, grass::Get, grass::Set).Help("GrassShape_Help"),
};

constexpr leaf::Entry VILLAGER_ENTRIES[] = {
    leaf::Switch("NoMovingOut", &g_Settings.isMovingOutStopped).Help("NoMovingOut_Help"),
    leaf::Switch("NoMovingIn", &g_Settings.isMovingInStopped).Help("NoMovingIn_Help"),
};

constexpr leaf::Entry GAME_ENTRIES[] = {
    leaf::Button("Clock", gameclock::Open).Verb("Clock_Set").Help("Clock_Help"),
    leaf::Switch("FastGame", &g_Settings.isGameFast)
        .Help("FastGame_Help")
        .EachFrame(gamespeed::Update)
        .OnChange(gamespeed::Update),
    leaf::Switch("FastText", &g_Settings.isTextFast).Help("FastText_Help").EachFrame(fasttext::Update),
    leaf::Switch("Updates", leaf::IsUpdateSearched, leaf::SetUpdateSearched).Help("Updates_Help"),
};

constexpr leaf::Entry MAIN_ENTRIES[] = {
    leaf::Folder("Player", PLAYER_ENTRIES).Help("Player_Help"),
    leaf::Folder("Town", TOWN_ENTRIES).Help("Town_Help"),
    leaf::Folder("Villagers", VILLAGER_ENTRIES).Help("Villagers_Help"),
    leaf::Folder("Game", GAME_ENTRIES).Help("Game_Help"),
};

// (the settings of the protections are 0 while they are on: protection/dCheckSettings.h)
template <u8 Settings::*IS_OFF>
s32 IsOn()
{
    return !(g_Settings.*IS_OFF);
}
template <u8 Settings::*IS_OFF>
leaf::Message TurnOff()
{
    g_Settings.*IS_OFF = 1;
    return NULL;
}
template <u8 Settings::*IS_OFF>
leaf::Message SetOn(s32 value)
{
    if (value == 0) {
        return leaf::Question("CheckOff_Ask", "CheckOff_Yes", TurnOff<IS_OFF>);
    }
    g_Settings.*IS_OFF = 0;
    return NULL;
}

constexpr leaf::Entry PROTECTION_ENTRIES[] = {
    leaf::Switch("CheckActions", IsOn<&Settings::isActionCheckOff>, SetOn<&Settings::isActionCheckOff>)
        .Help("CheckActions_Help"),
    leaf::Switch("CheckData", IsOn<&Settings::isDataCheckOff>, SetOn<&Settings::isDataCheckOff>).Help("CheckData_Help"),
    leaf::Switch("CheckItems", IsOn<&Settings::isItemCheckOff>, SetOn<&Settings::isItemCheckOff>).Help("CheckItems_Help"),
    leaf::Switch("CheckBadges", IsOn<&Settings::isBadgeCheckOff>, SetOn<&Settings::isBadgeCheckOff>)
        .Help("CheckBadges_Help"),
};

void Start()
{
    friendsession::Initialize();
    daychange::Initialize();
    itemground::Initialize();
    flowers::Initialize();
    shops::Initialize();
    pockets::Initialize();
    census::Initialize();
    moving::Initialize();
}

void Update()
{
    grass::Update();
    grasseditor::UpdatePicture();
    itemplace::Update();
    flowers::Update();
    itembuilder::Update();
    census::Update();
    protection::Update();
}

constexpr leaf::Plugin PLUGIN = leaf::Plugin("LEAF_MAIN", "Title", MAIN_ENTRIES)
                                    .Protection(leaf::Folder("Protection", PROTECTION_ENTRIES).Help("Protection_Help"))
                                    .Settings(&g_Settings)
                                    .OnStart(Start)
                                    .OnFrame(Update);
} // namespace

const leaf::Plugin& leaf::GetPlugin()
{
    return PLUGIN;
}
