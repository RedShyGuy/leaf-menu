#pragma once

#include "types.h"
#include "field/dFieldAttribute.h"

class Field;

namespace stage {
enum Name : u8
{
    NAME_VILLAGE = 0,
    NAME_PLAYER_HOUSE_0_1F = 3, // the main room (or tent) of the first player
    NAME_LOBBY_ISLAND = 104,     // Tortimer Island
    NAME_ISLAND_HUT_0 = 129,
    NAME_ISLAND_HUT_9 = 138,
    NAME_NONE = 165, // (as an argument: the current one)
};

enum Kind : u32
{
    KIND_OUTDOOR = 1 << 2,
    KIND_INDOOR = 1 << 3,
    KIND_VILLAGE = 1 << 5,
    KIND_PLAYER_HOUSE = 1 << 7,
    KIND_DOWNTOWN = 1 << 9,
    KIND_TOUR = 3 << 19, // (two kinds) the islands of the tours
};

Name GetCurrent();
bool IsKind(u32 kind, Name name);
// NULL: not in memory
Field* GetField(FieldName name);
} // namespace stage

// the field of a place (FIELD_NAME_CURRENT for places without one of their own)
FieldName GetFieldName(stage::Name name);
