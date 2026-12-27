#pragma once

#include "leaf/dEntry.h"

namespace state {
// Whether the save of the own town can be changed now: the message why not, or none (Message::IsNone).
leaf::Message CheckOwnTown();
} // namespace state
