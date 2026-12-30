#pragma once

#include "leaf/dEntry.h"

namespace state {
// Whether the save of the own town can be changed now: the message why not, or none (Message::IsNone).
leaf::Message CheckOwnTown();
// Whether the town in memory is the own one, also with visitors (a guest has the town of the host in memory).
bool IsOwnTown();
} // namespace state
