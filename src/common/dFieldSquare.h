#pragma once

#include "types.h"

// The square the player moves through a place outdoors, with the camera that follows it: for the windows of the framework that
// change the place (leaf::CatalogBuilder, leaf::Painter).
namespace fieldsquare {
struct Unit
{
    s32 x;
    s32 z;
};
bool IsSame(const Unit& a, const Unit& b);

// the player is in a place where it works
bool IsHere();
// false: there is no player
bool GetPlayerUnit(Unit* unit);

// the square is at the player, or (isBack) where it was in the last window, and the camera goes to it
void Begin(bool isBack);
void End();
// in every frame between them
void UpdateCamera();
// false: it is at the edge
bool Move(s32 x, s32 z);

const Unit& GetCenter();
// size: the units of the square in both directions, index: below size * size
Unit GetUnit(s32 index, s32 size);
} // namespace fieldsquare
