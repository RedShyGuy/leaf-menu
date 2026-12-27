#pragma once

#include "nn/math/math_Vector3.h"
#include "types.h"

// the camera of the game (without one these do nothing)
namespace camera {
enum SettingIndex : u8
{
    SETTING_TOWN = 0,      // 300 away
    SETTING_DOWNTOWN = 17, // 275 away
};
// how the camera goes to its new place
const s8 TRANSITION_NORMAL = 0; // (24 frames)

// the camera leaves the player and looks at the position
void SetSettingAt(const nn::math::VEC3* position, u8 setting, s8 transition, u8 depthFlag);
// moves it after SetSettingAt
void SetTargetPosition(const nn::math::VEC3* position);
// back to the player
void EndState();
} // namespace camera
