#pragma once

// Nothing stops the player: buildings and water are ground to walk on, everything else is walked through.
namespace walkover {
// in every frame while it is on
void Update();
// after a change
void Change();
} // namespace walkover
