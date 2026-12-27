#pragma once

namespace reload {
// Whether the player sees the town, so that it has to be loaded again to show a change. (Inside it is loaded on the way out.)
bool IsNeeded();
// The town is loaded again, the player comes out of the house of the mayor. For leaf::Close: the menu has to be closed.
void ToHouse();
} // namespace reload
