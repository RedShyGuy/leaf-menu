#pragma once

#include "types.h"

namespace nw {
namespace ut {
// a pointer in a file: the distance from itself (0: none)
struct Offset
{
    template <typename T>
    T* To()
    {
        return offset != 0 ? reinterpret_cast<T*>(reinterpret_cast<u8*>(this) + offset) : NULL;
    }

    s32 offset;
};
ASSERT_SIZE(Offset, 0x4);

// a dictionary in a file
class ResDicPatricia
{
public:
    struct Data;

    explicit ResDicPatricia(const Data* data) : m_pData(data) {}
    // the data of the name (NULL: not found)
    void* GetData(const char* key) const;

    const Data* m_pData; // 0x0
};
} // namespace ut

namespace gfx {
namespace res {
struct ResDicInfo
{
    s32 count;      // 0x0
    ut::Offset dic; // 0x4
};

// an image of a texture
struct ResImageData
{
    u32 height;             // 0x00
    u32 width;              // 0x04
    u32 size;               // 0x08 bytes
    ut::Offset data;        // 0x0C
    void* pAllocator;       // 0x10
    u32 bitsPerPixel;       // 0x14
    void* pLocationAddress; // 0x18 the copy the graphics chip reads (NULL: none)
    u32 locationArea;       // 0x1C the memory of the copy (ResImageTextureData::AREA_*)
};
ASSERT_SIZE(ResImageData, 0x20);

struct ResImageTextureData
{
    static const u32 TYPE_IMAGE = 0x20000011;
    static const u32 FORMAT_ETC1A4 = 13;
    static const u32 AREA_VRAM_A = 0x20000;
    static const u32 AREA_VRAM_B = 0x30000;

    u32 typeInfo;       // 0x00
    u8 unk_0x4[0x30];
    u32 format;         // 0x34
    ut::Offset image;   // 0x38 ResImageData
};
ASSERT_SIZE(ResImageTextureData, 0x3C);

// the start of a graphics file (.bcres)
struct ResGraphicsFileData
{
    ResGraphicsFileData() = delete; // (cut off, only what is used is here)

    u8 unk_0x0[0x1C];
    ResDicInfo models;   // 0x1C
    ResDicInfo textures; // 0x24
};

// Copies data to the VRAM with the next drawn frames; the source has to stay until then. (a variable of the game that
// points to its function)
extern void (*g_pAddVramDmaCommand)(const void* pSource, void* pDestination, int size);
} // namespace res
} // namespace gfx
} // namespace nw
