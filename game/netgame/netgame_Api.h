#pragma once

#include "types.h"

namespace netgame {
enum Type
{
    TYPE_NONE = 0,
    TYPE_FRIEND_MATCH = 1,
    TYPE_RANDOM_MATCH = 2,
    TYPE_DREAM = 3,
};

enum PlayerNo
{
    PLAYER_NO_HOST = 0,
    PLAYER_NO_MY_NO = 4, // the player of this console
    PLAYER_NO_MAX = 4,
    PLAYER_NO_TARGET_ALL = 4, // (EnqueuePacket)
};

bool IsMultiPlayer();
Type GetNetgameType();
PlayerNo GetMyPlayerNo();
// whether there is another player now
bool IsMultiplePlayer();
// sends a packet (PacketId) with the others of this frame
void EnqueuePacket(u8 type, PlayerNo target, const void* data, size_t size);
} // namespace netgame
