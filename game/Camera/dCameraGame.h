#pragma once

#include "nn/math/math_Vector3.h"
#include "types.h"

// the camera of the game (cut off, only what is used is named)
class CameraGame
{
public:
    enum State : u8
    {
        STATE_SETTING_AT = 22, // after camera::SetSettingAt
    };
    struct Placement
    {
        nn::math::VEC3 position; // 0x00
        nn::math::VEC3 offset;   // 0x0C
        u16 rotation[2];         // 0x18
        f32 distance;            // 0x1C
    };

    CameraGame() = delete;

    static CameraGame* s_pInstance; // (NULL: there is none)

    u8 unk_0x0[0xF2];
    State m_State;     // 0x0F2
    u8 unk_0xF3;
    Placement m_From;  // 0x0F4
    Placement m_To;    // 0x114 (a transition goes there from m_From)
    u8 m_SettingIndex; // 0x134 camera::SettingIndex
    u8 unk_0x135[3];
};
ASSERT_SIZE(CameraGame, 0x138);
