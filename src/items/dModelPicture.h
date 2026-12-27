#pragma once

#include "leaf/dCatalog.h"
#include "types.h"

// Pictures of the trees, bushes and stones: the game has none for them, so they are drawn from its 3D models (without the
// graphics chip, a few triangles per frame).
namespace modelpicture {
// from where the model is seen
struct View
{
    f32 sinPitch;
    f32 cosPitch;
    f32 sinYaw;
    f32 cosYaw;
};

namespace detail {
constexpr f32 Sin(f32 degrees)
{
    const f32 x = degrees * 3.14159265f / 180.0f;
    f32 sum = x;
    f32 part = x;
    for (s32 i = 1; i < 8; i++) {
        part *= -x * x / (2 * i * (2 * i + 1));
        sum += part;
    }
    return sum;
}
} // namespace detail

// in degrees, up to 90; pitch: from above, yaw: from the side
constexpr View MakeView(f32 pitch, f32 yaw = 0.0f)
{
    return {detail::Sin(pitch), detail::Sin(90.0f - pitch), detail::Sin(yaw), detail::Sin(yaw < 0 ? 90.0f + yaw : 90.0f - yaw)};
}

// a model of Fg/Bcres/Season<season>.bcres
struct Model
{
    const char* name;
    const char* texture;
    u8 season;
    View view;
    f32 size; // of the picture (1: all of it)
};

// Draws a bit more of the picture; true: it is done (empty when the model cannot be loaded). Until then the model has to
// be the same. The memory comes from the current heap.
bool Draw(const Model& model, leaf::CatalogPixel* pixels);
// gives the memory back
void End();
} // namespace modelpicture
