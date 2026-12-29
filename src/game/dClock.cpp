#include "game/dClock.h"

#include "Bs/dBsMenuMgr.h"
#include "Other/dCompanion.h"
#include "Sv/dSvPlayer.h"
#include "common/dState.h"
#include "stage/stage_Api.h"
#include "time/time_Api.h"

namespace gameclock {
namespace {
// the calendar of the game begins on this day at 6:00
const s32 FIRST_YEAR = 2012;
const s32 DAY_BEGIN = 6;

// The game only lets a new day begin in these states: else it would come later, at a time when nobody expects it.
leaf::Message Check()
{
    const leaf::Message message = state::CheckOwnTown();
    if (!message.IsNone()) {
        return message;
    }
    const stage::Name place = stage::GetCurrent();
    if (!stage::IsKind(stage::KIND_VILLAGE, place) && !stage::IsKind(stage::KIND_DOWNTOWN, place)) {
        return leaf::Warning("Clock_Outside_Text");
    }
    const SvPlayer* player = SvGetCurrentPlayer();
    if (player == NULL || !player->playerFlags.finishedIntroduction) {
        return leaf::Warning("Clock_Introduction_Text");
    }
    if (player->playerFlags.isTownUpdateDue || g_Byte0x951155 != 0) {
        return leaf::Warning("Clock_Busy_Text");
    }
    return NULL;
}

// The window also takes the hours before the first day, which belong to no day of the game.
void MoveToFirstDay()
{
    nn::fnd::DateTimeParameters date = *time::GetCurrentDate();
    if (date.year == FIRST_YEAR && date.month == 1 && date.day == 1 && date.hour < DAY_BEGIN) {
        date.hour = DAY_BEGIN;
        date.minute = 0;
        time::SetCurrentDate(date);
        time::SaveOffset();
    }
}

leaf::Message Set()
{
    const leaf::Message message = Check();
    return message.IsNone() ? leaf::OpenGameMenu(BsMenuMgr::MENU_SETUP_TIME_CLOCK, MoveToFirstDay) : message;
}
} // namespace

leaf::Message Open()
{
    const leaf::Message message = Check();
    // (the window has no way back)
    return message.IsNone() ? leaf::Question("Clock_Ask", "Clock_Set", Set) : message;
}
} // namespace gameclock
