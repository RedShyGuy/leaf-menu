#pragma once

#include "leaf/dPainter.h"

// Painting how worn the grass of the own town is. It shows at once: the copies that the game draws with are renewed.
namespace grasseditor {
extern const leaf::Painter PAINTER;

// in every frame
void UpdatePicture();
} // namespace grasseditor
