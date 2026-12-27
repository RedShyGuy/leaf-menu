#pragma once

#include "nn/math/math_Vector3.h"
#include "types.h"

// what a player does (only what is used is here)
struct PlayerActionInfo
{
    // how AcPlayer::ApplyMove moves the player in the action
    enum MoveKind
    {
        MOVE_KIND_WALK = 0, // on the ground, with collision
        MOVE_KIND_FIXED = 3, // the action sets the position
    };

    u32 GetMoveKind() const { return unknown5 & 15; }

    u8 unk_0x0[5];
    u8 unknown5;
    u8 unk_0x6[4];
};
ASSERT_SIZE(PlayerActionInfo, 0xA);

// (NULL: no such action)
const PlayerActionInfo* GetPlayerActionInfo(u8 action);

// a player in the world (only what is used is here)
class AcPlayer
{
public:
    AcPlayer() = delete;

    // m_ActionFlags (the names are ours)
    enum ActionFlag
    {
        ACTION_FLAG_COLLISION = 6,       // walking is tested against the ground, buildings, trees and items
        ACTION_FLAG_ARRIVING_55 = 55,    // (two states of an arrival that set the height themselves)
        ACTION_FLAG_ARRIVING_56 = 56,
        ACTION_FLAG_KEEP_HEIGHT = 88,    // the player does not fall (the game uses it in the boat)
    };
    // m_StateFlags
    enum StateFlag
    {
        STATE_FLAG_SWIMMING = 5,
        STATE_FLAG_SITTING_BOAT = 6,
    };

    bool IsActionFlag(ActionFlag flag) const { return (m_ActionFlags[flag >> 3] >> (flag & 7)) & 1; }
    void SetActionFlag(ActionFlag flag, bool isOn)
    {
        const u8 bit = 1 << (flag & 7);
        m_ActionFlags[flag >> 3] = isOn ? m_ActionFlags[flag >> 3] | bit : m_ActionFlags[flag >> 3] & ~bit;
    }
    bool IsStateFlag(StateFlag flag) const { return (m_StateFlags[flag >> 3] >> (flag & 7)) & 1; }

    u8 unk_0x0[0x14];
    nn::math::VEC3_ m_Position;       // 0x14
    nn::math::VEC3_ m_BackupPosition; // 0x20 where the player was before the last move
    s16 m_RotationX;                  // 0x2C
    u16 m_RotationY;                  // 0x2E the direction (0x10000: a full turn, 0: to the front of the screen)
    u8 unk_0x30[0x141];
    u8 m_ActionFlags[12];             // 0x171
    u8 unk_0x17D[0x2C];
    u8 m_CurrentAction;               // 0x1A9
    u8 unk_0x1AA[6];
    u32 m_Unknown1B0;                 // 0x1B0 bit 0: made without collision
    u8 unk_0x1B4[0x711];
    u8 m_StateFlags[2];               // 0x8C5
    u8 unk_0x8C7[0xC91];
    nn::math::VEC3_ m_Unknown1558;    // 0x1558 the last free place: the game puts the player back there
};
static_assert(offsetof(AcPlayer, m_BackupPosition) == 0x20);
static_assert(offsetof(AcPlayer, m_RotationY) == 0x2E);
static_assert(offsetof(AcPlayer, m_ActionFlags) == 0x171);
static_assert(offsetof(AcPlayer, m_CurrentAction) == 0x1A9);
static_assert(offsetof(AcPlayer, m_Unknown1B0) == 0x1B0);
static_assert(offsetof(AcPlayer, m_StateFlags) == 0x8C5);
static_assert(offsetof(AcPlayer, m_Unknown1558) == 0x1558);
