#include "player/dWalkOver.h"

#include "Ac/dAcPlayer.h"
#include "Player/dPlayerApi.h"
#include "common/dSettings.h"
#include "field/dFdInfo.h"
#include "field/dFieldMath.h"
#include "stage/stage_Api.h"

namespace walkover {
namespace {
using nn::math::VEC3;
using nn::math::VEC3_;

// as in the game: what a player falls in a frame
const f32 FALL_SPEED = 16.0f;
// Walls inside are at least 96 high and stand on the floor, shelves and stages are at most 64 high.
const f32 WALL_HEIGHT_MIN = 96.0f;
// more than the steps of stairs
const f32 STEP_HEIGHT_MAX = 24.0f;
// how near the player comes to a wall. More than a step of a running player (6.3), so that none ends in the wall.
const f32 WALL_DISTANCE = 12.0f;

// whether ACTION_FLAG_KEEP_HEIGHT is set by us
bool s_IsHeightKept;

f32 GetGroundHeight(const VEC3& position)
{
    const f32 height = FdInfo::GetHeight(position, FIELD_NAME_CURRENT);
    if (FdInfo::IsPart95E93E2(position, FIELD_NAME_CURRENT)) {
        const f32 sea = GetWaterSurfaceHeight();
        return height > sea ? height : sea;
    }
    // (not for all: inside, the floor is lower than the sea)
    return FdInfo::IsPart95E93ENonZero(position, FIELD_NAME_CURRENT)
               ? FdInfo::GetSurfaceHeight(position, FIELD_NAME_CURRENT)
               : height;
}

// the end of the field, and inside the walls (for a player at the height y)
bool IsWall(const VEC3& position, f32 y)
{
    if (FdInfo::GetAttribute(position, FIELD_NAME_CURRENT) == FIELD_ATTRIBUTE_NONE) {
        return true;
    }
    if (!stage::IsKind(stage::KIND_INDOOR, stage::GetCurrent())) {
        return false;
    }
    const f32 height = FdInfo::GetHeight(position, FIELD_NAME_CURRENT);
    return height >= WALL_HEIGHT_MIN && height - y > STEP_HEIGHT_MAX;
}

// The game does not test the walk any more, so this stops the player at walls. Each direction on its own: the player
// slides along the wall.
void StopAtWalls(AcPlayer* player)
{
    const VEC3_& from = player->m_BackupPosition;
    VEC3_& to = player->m_Position;
    const f32 x = to.x - from.x;
    const f32 z = to.z - from.z;
    if (x != 0.0f && IsWall(VEC3(to.x + __builtin_copysignf(WALL_DISTANCE, x), from.y, from.z), from.y)) {
        to.x = from.x;
    }
    if (z != 0.0f && IsWall(VEC3(to.x, from.y, to.z + __builtin_copysignf(WALL_DISTANCE, z)), from.y)) {
        to.z = from.z;
    }
}

// Puts the player on the ground. The height is seen in the next frame, after the next step, so it is the one there.
void KeepOnGround(AcPlayer* player)
{
    const VEC3_& from = player->m_BackupPosition;
    VEC3_& position = player->m_Position;
    const VEC3 next(position.x * 2.0f - from.x, position.y, position.z * 2.0f - from.z);
    f32 height = GetGroundHeight(position);
    if (!IsWall(next, from.y)) {
        // (at the edge of a roof the player falls when the step is done)
        const f32 nextHeight = GetGroundHeight(next);
        height = height - nextHeight > FALL_SPEED ? height : nextHeight;
    }
    const f32 fallen = position.y - FALL_SPEED;
    position.y = height > fallen ? height : fallen;
}

// (otherwise the game has put the player somewhere)
bool IsStep(const AcPlayer* player)
{
    const VEC3_& from = player->m_BackupPosition;
    const VEC3_& to = player->m_Position;
    return __builtin_fabsf(to.x - from.x) < FdInfo::UNIT_WORLD_SIZE &&
           __builtin_fabsf(to.z - from.z) < FdInfo::UNIT_WORLD_SIZE;
}

bool IsFree(const VEC3& position)
{
    return HasAttributeFlag01(FdInfo::GetAttribute(position, FIELD_NAME_CURRENT));
}

u32 GetMoveKind(const AcPlayer* player)
{
    const PlayerActionInfo* info = GetPlayerActionInfo(player->m_CurrentAction);
    return info != NULL ? info->GetMoveKind() : PlayerActionInfo::MOVE_KIND_WALK;
}

bool IsOnFoot(const AcPlayer* player)
{
    return GetMoveKind(player) == PlayerActionInfo::MOVE_KIND_WALK &&
           !player->IsStateFlag(AcPlayer::STATE_FLAG_SWIMMING) &&
           !player->IsStateFlag(AcPlayer::STATE_FLAG_SITTING_BOAT) &&
           !player->IsActionFlag(AcPlayer::ACTION_FLAG_ARRIVING_55) &&
           !player->IsActionFlag(AcPlayer::ACTION_FLAG_ARRIVING_56);
}

// The game gets the height back. (In the boat it keeps the height itself.)
void ReleaseHeight(AcPlayer* player)
{
    if (s_IsHeightKept && !player->IsStateFlag(AcPlayer::STATE_FLAG_SITTING_BOAT)) {
        player->SetActionFlag(AcPlayer::ACTION_FLAG_KEEP_HEIGHT, false);
    }
    s_IsHeightKept = false;
}

void Stop(AcPlayer* player)
{
    if (IsOnFoot(player) && !IsFree(player->m_Position)) {
        // on a roof, on water or in a wall: back to the last place where the player can stand
        player->m_Position = player->m_Unknown1558;
        player->m_BackupPosition = player->m_Unknown1558;
    }
    ReleaseHeight(player);
    if ((player->m_Unknown1B0 & 1) == 0) {
        player->SetActionFlag(AcPlayer::ACTION_FLAG_COLLISION, true);
    }
}
} // namespace

void Update()
{
    AcPlayer* player = PlayerGetActor(netgame::PLAYER_NO_MY_NO, false);
    if (player == NULL) {
        return;
    }
    // (in the sea as always: without collision a swimming player would climb the land)
    player->SetActionFlag(AcPlayer::ACTION_FLAG_COLLISION, player->IsStateFlag(AcPlayer::STATE_FLAG_SWIMMING));
    if (!IsOnFoot(player)) {
        // (not while the action moves the player: it may be getting into the boat, and then the game keeps the height)
        if (GetMoveKind(player) != PlayerActionInfo::MOVE_KIND_FIXED) {
            ReleaseHeight(player);
        }
        return;
    }
    player->SetActionFlag(AcPlayer::ACTION_FLAG_KEEP_HEIGHT, true);
    s_IsHeightKept = true;
    if (!IsStep(player)) {
        return;
    }
    StopAtWalls(player);
    KeepOnGround(player);
    if (IsFree(player->m_Position)) {
        player->m_Unknown1558 = player->m_Position;
    }
}

void Change()
{
    AcPlayer* player = PlayerGetActor(netgame::PLAYER_NO_MY_NO, false);
    if (!g_Settings.isWalkingOver && player != NULL) {
        Stop(player);
    }
}
} // namespace walkover
