#include "common/dState.h"

#include "Player/dPlayerApi.h"
#include "Sv/dSvGardenPlus.h"
#include "Sv/dSvSaveIo.h"
#include "netgame/netgame_Api.h"

namespace state {
leaf::Message CheckOwnTown()
{
    if (GetGardenPlus() == NULL || netgame::IsMultiPlayer() || netgame::GetNetgameType() != netgame::TYPE_NONE ||
        !PlayerIsOwnSaveValid()) {
        return leaf::Warning("NotOwnTown_Text");
    }
    if (g_SvIsSaving != 0 || SvSaveIo::IsSaving()) {
        return leaf::Warning("Saving_Text");
    }
    return NULL;
}

bool IsOwnTown()
{
    return netgame::GetNetgameType() != netgame::TYPE_DREAM &&
           (!netgame::IsMultiPlayer() || netgame::GetMyPlayerNo() == netgame::PLAYER_NO_HOST);
}
} // namespace state
