#include "player/dPermit.h"

#include "Sv/dSvFgNameId.h"
#include "Sv/dSvGardenPlus.h"
#include "common/dReload.h"
#include "common/dState.h"
#include "house/dFirstHouse.h"
#include "stage/stage_Api.h"

namespace permit {
namespace {
const u32 MAYOR = 0; // (the first player of a town)
const s32 POINTS_MAX = 100;

// what Isabelle says when the permit arrives, without the talk around it: it is here, the two things a mayor can do,
// ordinances, public works, the chair
const char* const TALK_LABELS[] = {"060", "062", "063", "064", "065", "066"};
constexpr leaf::Talk TALK = leaf::Talk("STR_SPNpc_name", "001", "NPC_Secretary", TALK_LABELS);

// the roofs Tom Nook offers for the first house
const char* const ROOFS[] = {"Roof_Red", "Roof_Blue", "Roof_Yellow", "Roof_Green"};
const u16 ROOF_ITEMS[] = {item::ID_RED_ROOF, item::ID_BLUE_ROOF, item::ID_YELLOW_ROOF, item::ID_GREEN_ROOF};

leaf::Message LoadTown()
{
    return leaf::Close(reload::ToHouse);
}

// The town with the new house is loaded when Isabelle has finished. The player is told before: it moves them to the house.
leaf::Message ShowHouse()
{
    return reload::IsNeeded() ? leaf::Info("Permit_HouseReady_Text", LoadTown) : leaf::Message(NULL);
}

void Give()
{
    SvGardenData& data = GetGardenPlus()->data;
    SvPlayer& mayor = data.players.players[MAYOR];
    SvPlayerFlags& flags = mayor.playerFlags;
    // (the points first: they are refused after the permit was sent in)
    flags.knowsPermitRequirements = 1;
    AddPermitPoints(&mayor, POINTS_MAX, false);
    flags.permitIntroduction = 1;
    flags.permitFinished = 1;
    flags.permitApproval = 1;
    flags.permitApprovalArrived = 1;
    flags.mayorJobIntroduction = 1;
    data.GetStrcData().UnlockPwp(SV_PWP_UNLOCK_DEFAULT);
    // (the game gives the permit on a later day at the earliest: else Isabelle would not know of it today)
    mayor.dayFlags.finishedIntroductionToday = 0;
}

// the message why the permit cannot be given now, or none
leaf::Message Check()
{
    const leaf::Message message = state::CheckOwnTown();
    if (!message.IsNone()) {
        return message;
    }
    const SvPlayer& mayor = GetGardenPlus()->data.players.players[MAYOR];
    if (SvGetCurrentPlayer() != &mayor) {
        return leaf::Warning("Permit_NotMayor_Text");
    }
    if (mayor.playerFlags.mayorJobIntroduction) {
        return leaf::Info("Permit_Have_Text");
    }
    // (else the introduction would go on, but with a permit and a house; the tent is a part of it)
    if (!mayor.playerFlags.finishedIntroduction) {
        return leaf::Warning("Permit_Introduction_Text");
    }
    if (house::GetState(MAYOR) != house::STATE_BUILT && stage::GetCurrent() == stage::NAME_PLAYER_HOUSE_0_1F) {
        return leaf::Warning("Permit_InTent_Text");
    }
    return NULL;
}

leaf::Message FinishHouse()
{
    const leaf::Message message = Check();
    if (!message.IsNone()) {
        return message;
    }
    house::Finish(MAYOR);
    Give();
    return leaf::Say(TALK, ShowHouse);
}

s32 GetRoof()
{
    return leaf::CHOICE_NONE;
}

leaf::Message BuildHouse(s32 roof)
{
    const leaf::Message message = Check();
    if (!message.IsNone()) {
        return message;
    }
    house::Order(MAYOR, ROOF_ITEMS[roof]);
    Give();
    return leaf::Say(TALK, ShowHouse);
}

constexpr leaf::Entry ROOF_CHOICE = leaf::Choice("Roof", ROOFS, GetRoof, BuildHouse).Help("Roof_Help");

leaf::Message ChooseRoof()
{
    return leaf::Pick(ROOF_CHOICE);
}
} // namespace

leaf::Message Get()
{
    const leaf::Message message = Check();
    if (!message.IsNone()) {
        return message;
    }
    switch (house::GetState(MAYOR)) {
    case house::STATE_TENT:
        return leaf::Question("Permit_NeedsHouse_Text", "Permit_ChooseRoof", ChooseRoof);
    case house::STATE_ORDERED:
        return leaf::Question("Permit_FinishHouse_Text", "Permit_FinishHouse", FinishHouse);
    default:
        Give();
        return leaf::Say(TALK);
    }
}
} // namespace permit
