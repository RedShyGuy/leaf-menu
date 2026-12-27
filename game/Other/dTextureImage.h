#pragma once

#include "types.h"

// a picture as the graphics chip reads it, in tiles of 8x8 pixels
struct TextureImage
{
    void* m_pData; // 0x0
    u32 m_Width;   // 0x4
    u32 m_Height;  // 0x8
};
ASSERT_SIZE(TextureImage, 0xC);

// with 8 bits for every pixel
struct TextureImage8 : public TextureImage
{
    TextureImage8(u8* data, u32 width, u32 height) : TextureImage{data, width, height} {}

    u8 GetPixel(u32 x, u32 y) const;
    void SetPixel(u32 x, u32 y, u8 value);
};
ASSERT_SIZE(TextureImage8, 0xC);
