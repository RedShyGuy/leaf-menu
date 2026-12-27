#pragma once

// Protection against crashes that other players cause. Everything from the network passes a filter first: it repairs or removes
// what the game cannot handle. It changes no code of the game.
namespace protection {
// has to be called in every frame
void Update();
} // namespace protection
