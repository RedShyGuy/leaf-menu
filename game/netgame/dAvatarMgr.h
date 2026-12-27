#pragma once

#include "net/dSystemCallback.h"
#include "netgame/netgame_Api.h"

namespace netgame {
// the players of the session: takes what the network receives (only what is used is here)
class AvatarMgr : public net::SystemCallback
{
public:
    // PLAYER_NO_MAX: not a player
    PlayerNo GetPlayerNo(const nn::pia::StationId& station) const;
};
} // namespace netgame
