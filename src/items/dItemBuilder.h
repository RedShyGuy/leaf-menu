#pragma once

#include "leaf/dCatalog.h"

// Building outdoors: a square on the ground, which the camera follows (leaf::CatalogBuilder). What it puts there goes through
// the requests of the game, as when a player plants, so all players see it and the host decides. What it takes away goes as
// when a flower is trampled.
namespace itembuilder {
extern const leaf::CatalogBuilder BUILDER;
// in every frame, also with a closed menu: goes on with the changes that still wait
void Update();
} // namespace itembuilder
