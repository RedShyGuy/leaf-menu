#pragma once

// Visiting a friend on Pretendo: its server does not search sessions by their owner, but it tells which sessions a player is
// in.
namespace friendsession {
// sets the hook, once at the start
void Initialize();
} // namespace friendsession
