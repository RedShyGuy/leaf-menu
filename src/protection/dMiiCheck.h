#pragma once

#include "Sv/dSvPlayer.h"

namespace miicheck {
// A face that is broken goes away, the player then has the normal one. The game does not test whether the model of the face
// could be made, and draws it anyway.
void Clean(SvPlayerMii* mii);
} // namespace miicheck
