#pragma once

#include "field/dFieldAttribute.h"
#include "types.h"

struct Vector2i
{
    s32 x;
    s32 y;
};

// Makes the ground of a building (doors, walls). isPlaced: also takes away what lies there; it goes to the lost and found.
void Func5282E0(const Vector2i* unit, u8 structure, FieldName field, bool isPlaced);
