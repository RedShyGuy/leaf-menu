#include "common/dReload.h"

#include "stage/dTransitionMgr.h"
#include "stage/stage_Api.h"

namespace reload {
namespace {
const u8 MAYOR = 0;
// (as when the player goes out of a building)
const u8 TYPE_OUT = 0;
const u8 FADER_OUT = 0;
const u8 TYPE_IN = 1;
const u8 FADER_IN = 1;
} // namespace

bool IsNeeded()
{
    return stage::GetCurrent() == stage::NAME_VILLAGE;
}

void ToHouse()
{
    // (another change of the place can have started meanwhile: it loads the town as well)
    stage::GetTransitionMgr()->TransitionToPlayerHouse(MAYOR, TYPE_OUT, FADER_OUT, TYPE_IN, FADER_IN);
}
} // namespace reload
