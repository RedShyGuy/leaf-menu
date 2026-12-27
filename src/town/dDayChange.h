#pragma once

// What the town keeps when the game lets days go by, while it is loaded: its grass, its items, and plants that would wilt. The
// game does its work first; then what it took away is put back.
namespace daychange {
// sets the hooks, once at the start
void Initialize();
} // namespace daychange
