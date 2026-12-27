#pragma once

#include "nw/gfx/res/gfx_ResGraphicsFile.h"
#include "types.h"

// The model data of a graphics file (.bcres), only what is used is named.
namespace nw {
namespace gfx {
namespace res {
// a list of pointers
struct ResPointerList
{
    template <typename T>
    T* Get(s32 index)
    {
        return index < count ? items.To<ut::Offset>()[index].To<T>() : NULL;
    }

    s32 count;        // 0x0
    ut::Offset items; // 0x4
};
ASSERT_SIZE(ResPointerList, 0x8);

// what the numbers of a vertex buffer or an index buffer are
enum ResNumberFormat
{
    NUMBER_FORMAT_S8 = 0x1400,
    NUMBER_FORMAT_U8 = 0x1401,
    NUMBER_FORMAT_S16 = 0x1402,
    NUMBER_FORMAT_U16 = 0x1403,
    NUMBER_FORMAT_F32 = 0x1406,
};

struct ResIndexStreamData
{
    static const u8 MODE_TRIANGLES = 0;

    u16 format;      // 0x00 ResNumberFormat
    u8 unk_0x2[2];
    u8 mode;         // 0x04
    u8 unk_0x5[3];
    u32 size;        // 0x08 bytes
    ut::Offset data; // 0x0C
};
ASSERT_SIZE(ResIndexStreamData, 0x10);

struct ResPrimitiveData
{
    ResPointerList indexStreams; // 0x0 ResIndexStreamData
};

struct ResPrimitiveSetData
{
    u8 unk_0x0[0xC];
    ResPointerList primitives; // 0xC ResPrimitiveData
};
ASSERT_SIZE(ResPrimitiveSetData, 0x14);

// a number or vector of every vertex
struct ResVertexStreamData
{
    enum Usage
    {
        USAGE_POSITION = 0,
        USAGE_NORMAL = 1,
        USAGE_COLOR = 3,
        USAGE_TEX_COORD_0 = 4,
    };

    u8 unk_0x0[4];
    u32 usage;     // 0x04
    u8 unk_0x8[0x1C];
    u16 format;    // 0x24 ResNumberFormat
    u8 unk_0x26[2];
    s32 dimension; // 0x28
    f32 scale;     // 0x2C
    s32 offset;    // 0x30 in the vertex
};
ASSERT_SIZE(ResVertexStreamData, 0x34);

struct ResInterleavedVertexStreamData
{
    static const u32 TYPE = 0x40000002;

    u32 typeInfo;           // 0x00
    u8 unk_0x4[0x10];
    u32 size;               // 0x14 bytes
    ut::Offset data;        // 0x18
    u8 unk_0x1C[8];
    s32 stride;             // 0x24
    ResPointerList streams; // 0x28 ResVertexStreamData
};
ASSERT_SIZE(ResInterleavedVertexStreamData, 0x30);

struct ResShapeData
{
    u8 unk_0x0[0x2C];
    ResPointerList primitiveSets; // 0x2C ResPrimitiveSetData
    u8 unk_0x34[4];
    ResPointerList vertexStreams; // 0x38 ResInterleavedVertexStreamData and others
};
ASSERT_SIZE(ResShapeData, 0x40);

struct ResModelData
{
    u8 unk_0x0[0xC4];
    ResPointerList shapes; // 0xC4 ResShapeData
};
ASSERT_SIZE(ResModelData, 0xCC);
} // namespace res
} // namespace gfx
} // namespace nw
