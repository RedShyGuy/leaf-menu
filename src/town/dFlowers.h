#pragma once

// No flower breaks when somebody runs over it: not under the player, and as the host not under the visitors either.
namespace flowers {
// sets the hooks, once at the start
void Initialize();
// in every frame
void Update();
} // namespace flowers
