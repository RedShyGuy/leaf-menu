#pragma once

#include "field/dFieldAttribute.h"
#include "nn/math/math_Vector3.h"

class Field;

// the ground of a place (only what is used is here)
class FdInfo
{
public:
    // a unit (what an item lies on) in the world
    static constexpr f32 UNIT_WORLD_SIZE = 32.0f;

    static Field* GetCurrentField();
    // the middle of a unit, on its ground
    static void ToCenterWorldWithUnitHeight(nn::math::VEC3* out, s32 x, s32 z);

    // with buildings (their roof) and without water; 0 outside of the field
    static f32 GetHeight(const nn::math::VEC3& position, FieldName field);
    // the same with the water of rivers and of the sea
    static f32 GetSurfaceHeight(const nn::math::VEC3& position, FieldName field);
    static FieldAttribute GetAttribute(const nn::math::VEC3& position, FieldName field);
    static FieldAttribute GetAttribute(s32 x, s32 z, FieldName field);
    // a unit where nothing can ever be
    static bool IsAttribute02_03_04_A2_A5_F8(s32 x, s32 z, FieldName field);
    // sea, river or waterfall
    static bool IsPart95E93ENonZero(const nn::math::VEC3& position, FieldName field);
    // the sea
    static bool IsPart95E93E2(const nn::math::VEC3& position, FieldName field);
};
