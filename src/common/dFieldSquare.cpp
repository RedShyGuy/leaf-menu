#include "common/dFieldSquare.h"

#include "Ac/dAcPlayer.h"
#include "Camera/camera_Api.h"
#include "Camera/dCameraGame.h"
#include "Player/dPlayerApi.h"
#include "field/dFdInfo.h"
#include "field/dField.h"
#include "netgame/netgame_Api.h"
#include "stage/stage_Api.h"

namespace fieldsquare {
namespace {
// the middle of the square
Unit s_Center;
// what the camera looks at: it follows the square softly
nn::math::VEC3 s_Look;
const f32 LOOK_RATE = 0.2f;

// the camera is further away than usual, at the same angle
const f32 CAMERA_DISTANCE = 360.0f;
const f32 CAMERA_DISTANCE_DOWNTOWN = 330.0f;

camera::SettingIndex GetCameraSetting(stage::Name stage)
{
    return stage::IsKind(stage::KIND_DOWNTOWN, stage) ? camera::SETTING_DOWNTOWN : camera::SETTING_TOWN;
}

bool MoveTo(const Unit& unit)
{
    const Field* field = FdInfo::GetCurrentField();
    if (IsSame(unit, s_Center) || field == NULL || field->GetFg(unit.x, unit.z, 0) == NULL) {
        return false;
    }
    s_Center = unit;
    return true;
}
} // namespace

bool IsSame(const Unit& a, const Unit& b)
{
    return a.x == b.x && a.z == b.z;
}

bool IsHere()
{
    return PlayerGetActor(netgame::PLAYER_NO_MY_NO, false) != NULL && FdInfo::GetCurrentField() != NULL &&
           stage::IsKind(stage::KIND_OUTDOOR, stage::GetCurrent());
}

bool GetPlayerUnit(Unit* unit)
{
    long x;
    long z;
    if (!PlayerGetPosition(x, z, netgame::PLAYER_NO_MY_NO, true)) {
        return false;
    }
    *unit = {static_cast<s32>(x), static_cast<s32>(z)};
    return true;
}

void Begin(bool isBack)
{
    Unit player;
    if (!IsHere() || !GetPlayerUnit(&player)) {
        return;
    }
    if (!isBack) {
        s_Center = player;
    }
    FdInfo::ToCenterWorldWithUnitHeight(&s_Look, s_Center.x, s_Center.z);
    camera::SetSettingAt(&s_Look, GetCameraSetting(stage::GetCurrent()), camera::TRANSITION_NORMAL, 0);
}

void End()
{
    camera::EndState();
}

void UpdateCamera()
{
    nn::math::VEC3 target;
    FdInfo::ToCenterWorldWithUnitHeight(&target, s_Center.x, s_Center.z);
    s_Look.x += (target.x - s_Look.x) * LOOK_RATE;
    s_Look.y += (target.y - s_Look.y) * LOOK_RATE;
    s_Look.z += (target.z - s_Look.z) * LOOK_RATE;
    camera::SetTargetPosition(&s_Look);

    // (the game begins the setting a frame later and only then writes its own distance)
    CameraGame* camera = CameraGame::s_pInstance;
    const camera::SettingIndex setting = GetCameraSetting(stage::GetCurrent());
    if (camera != NULL && camera->m_State == CameraGame::STATE_SETTING_AT && camera->m_SettingIndex == setting) {
        camera->m_To.distance = setting == camera::SETTING_DOWNTOWN ? CAMERA_DISTANCE_DOWNTOWN : CAMERA_DISTANCE;
    }
}

bool Move(s32 x, s32 z)
{
    // (along the edge it goes on in one direction)
    return MoveTo({s_Center.x + x, s_Center.z + z}) || MoveTo({s_Center.x + x, s_Center.z}) ||
           MoveTo({s_Center.x, s_Center.z + z});
}

const Unit& GetCenter()
{
    return s_Center;
}

Unit GetUnit(s32 index, s32 size)
{
    return {s_Center.x + index % size - size / 2, s_Center.z + index / size - size / 2};
}
} // namespace fieldsquare
