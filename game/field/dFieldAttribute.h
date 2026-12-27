#pragma once

#include "types.h"

// the field of a place
enum FieldName
{
    FIELD_NAME_CURRENT = 0,
    FIELD_NAME_TOWN = 1,
    FIELD_NAME_LOBBY_ISLAND = 30, // Tortimer Island
};

// what a unit of the ground is made of
enum FieldAttribute
{
    FIELD_ATTRIBUTE_NONE = 0x00, // outside of the field
    FIELD_ATTRIBUTE_LAST = 0xFE,
};

// the player can stand and dig there or put something down: not a building, a wall, a cliff or water
bool HasAttributeFlag01(FieldAttribute attribute);

// the most grass that can grow there (0: none)
u8 GetAttribute89155C(FieldAttribute attribute);

// whether the ground of a unit is right for an item, for a design, or for what grows (0: it is not)
bool HasAttributeFlag02At(s32 x, s32 z, FieldName field);
bool HasAttributeFlag04At(s32 x, s32 z, FieldName field);
u8 GetAttribute95EA3DAt(s32 x, s32 z, FieldName field);
