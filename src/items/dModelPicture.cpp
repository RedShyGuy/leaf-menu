#include "items/dModelPicture.h"

#include <cstddef>
#include <cstring>

#include "common/dFileRead.h"
#include "nw/gfx/res/gfx_ResGraphicsFile.h"
#include "nw/gfx/res/gfx_ResModel.h"
#include "sead/seadFixedSafeString.h"
#include "sead/seadHeap.h"
#include "sead/seadHeapMgr.h"
#include "ssys/ma/dFile.h"

namespace modelpicture {
namespace {
namespace res = nw::gfx::res;
using fileread::ReadAt;

const s32 PICTURE_SIZE = leaf::Catalog::PICTURE_SIZE;
// the picture is drawn larger and then made smaller, for smooth edges
const s32 SAMPLES = 4;
const s32 CANVAS_SIZE = PICTURE_SIZE * SAMPLES;
const s32 CANVAS_NUM = CANVAS_SIZE * CANVAS_SIZE;
// (the outline and a free pixel)
const f32 PICTURE_BORDER = 3.0f;
const f32 BOTTOM_BORDER = 1.5f;
const s16 DEPTH_FAR = -0x8000;
const f32 DEPTH_SCALE = 64.0f; // (the samples have whole numbers as depth)
const f32 AREA_MIN = 1.0e-6f;

// the light from above, a little from the left and the front
const f32 LIGHT_X = -0.3951f;
const f32 LIGHT_Y = 0.7408f;
const f32 LIGHT_Z = 0.5433f;
const f32 LIGHT_BASE = 0.72f;
const f32 LIGHT_RANGE = 0.42f;

const u8 ALPHA_MIN = 48;
// the samples a pixel needs to belong to the picture
const s32 COVER_MIN = 7;
const f32 OUTLINE_BRIGHTNESS = 0.42f;

// the pixels that are tested per frame, so the game does not stutter
const s32 WORK_PER_FRAME = 8000;

// A file has 850 KB, more than the menu has left, so only the parts of a model are read. (their sizes: a little more than the
// largest one has) The files can come from a mod, so nothing in them is sure: each number is checked before it is used.
const s32 NAME_SIZE = 32;
const s32 DICTIONARY_SIZE = 0xA00;
const s32 NAMES_SIZE = 0x900;
const s32 WINDOW_SIZE = 0x8C0;
const s32 VERTEX_DATA_SIZE = 0x2400;
const s32 VERTEX_MAX = 320;
const s32 INDEX_DATA_SIZE = 0x800;
const s32 STREAM_MAX = 16;
const s32 TEXTURE_SIZE = 0x8000;
// (what is read has floating point numbers: the console crashes when it loads one from an address that is no multiple of 4)
const s32 DATA_ALIGNMENT = 4;

struct Color
{
    u8 r;
    u8 g;
    u8 b;
    u8 a;
};

struct Vertex
{
    f32 x; // in samples, y downwards
    f32 y;
    f32 z; // (larger: nearer, in DEPTH_SCALE)
    f32 u;
    f32 v;
    f32 light;
};

// the entries of a dictionary: after its head and the first node, which has no name
struct DictionaryEntry
{
    u8 unk_0x0[8];
    s32 name; // (both: the distance from here, as nw::ut::Offset)
    s32 data;
};
const s32 DICTIONARY_HEAD_SIZE = 0x1C;
const s32 DICTIONARY_MAX = DICTIONARY_SIZE / sizeof(DictionaryEntry);

struct Work
{
    bool isDrawing; // (the model is ready)
    // the texture that is read
    const char* texture;
    s32 season;
    s32 textureWidth;
    s32 textureHeight;
    s32 indexNum;
    s32 index; // the next one
    bool isWideIndex;
    // the part of the file that is in the window
    u32 windowOffset;
    s32 windowSize; // (0: none)
    // (what is only needed while something is read)
    union
    {
        struct
        {
            alignas(DATA_ALIGNMENT) u8 dictionary[DICTIONARY_SIZE];
            char names[NAMES_SIZE];
        };
        struct
        {
            alignas(DATA_ALIGNMENT) u8 window[WINDOW_SIZE];
            alignas(DATA_ALIGNMENT) u8 vertexData[VERTEX_DATA_SIZE];
        };
    };
    alignas(DATA_ALIGNMENT) u8 indices[INDEX_DATA_SIZE];
    alignas(DATA_ALIGNMENT) u8 texels[TEXTURE_SIZE];
    Vertex vertices[VERTEX_MAX];
    Color colors[CANVAS_NUM];
    s16 depths[CANVAS_NUM];
};
Work* s_pWork;
sead::Heap* s_pHeap;

// --- the texture (ETC1A4: tiles of 8x8 texels with four blocks each)

const s32 BLOCK_SIZE = 4;
const s32 TILE_SIZE = 8;
const s32 BLOCKS_PER_TILE = 4;
const s32 COLOR_MODIFIERS[8][2] = {
    {2, 8}, {5, 17}, {9, 29}, {13, 42}, {18, 60}, {24, 80}, {33, 106}, {47, 183},
};
struct TextureBlock
{
    u32 alphas[2]; // 4 bits per texel, column by column
    u32 modifiers; // which of the two of the table, and above them the signs
    u32 colors;    // the two colors, their rows of the table and the flags
};
const u32 BLOCK_FLAG_FLIP = 1;       // the halves are above each other
const u32 BLOCK_FLAG_DIFFERENCE = 2; // the second color is a distance to the first

u8 ClampColor(s32 value)
{
    return value < 0 ? 0 : value > 255 ? 255 : value;
}

u8 DecodeChannel(u32 colors, s32 shift, bool isSecond, s32 modifier)
{
    const s32 value = colors >> shift & 0xFF;
    s32 channel;
    if ((colors & BLOCK_FLAG_DIFFERENCE) != 0) {
        channel = value >> 3;
        if (isSecond) {
            const s32 difference = value & 7;
            channel = (channel + (difference < 4 ? difference : difference - 8)) & 31;
        }
        channel = channel << 3 | channel >> 2;
    } else {
        channel = (isSecond ? value & 15 : value >> 4) * 17;
    }
    return ClampColor(channel + modifier);
}

Color GetTexel(const u8* texels, s32 width, s32 x, s32 y)
{
    const TextureBlock* blocks = reinterpret_cast<const TextureBlock*>(texels);
    const s32 tile = (y / TILE_SIZE) * (width / TILE_SIZE) + x / TILE_SIZE;
    const s32 part = (y % TILE_SIZE / BLOCK_SIZE) * 2 + x % TILE_SIZE / BLOCK_SIZE;
    const TextureBlock& block = blocks[tile * BLOCKS_PER_TILE + part];
    x %= BLOCK_SIZE;
    y %= BLOCK_SIZE;
    const s32 bit = x * BLOCK_SIZE + y;
    Color color;
    color.a = (block.alphas[bit / 8] >> (bit % 8 * 4) & 15) * 17;
    if (color.a < ALPHA_MIN) {
        return color;
    }
    const bool isSecond = ((block.colors & BLOCK_FLAG_FLIP) != 0 ? y : x) >= BLOCK_SIZE / 2;
    const s32* modifiers = COLOR_MODIFIERS[block.colors >> (isSecond ? 2 : 5) & 7];
    s32 modifier = modifiers[block.modifiers >> bit & 1];
    if ((block.modifiers >> (16 + bit) & 1) != 0) {
        modifier = -modifier;
    }
    color.r = DecodeChannel(block.colors, 24, isSecond, modifier);
    color.g = DecodeChannel(block.colors, 16, isSecond, modifier);
    color.b = DecodeChannel(block.colors, 8, isSecond, modifier);
    return color;
}

// a texture coordinate as a texel; beside the picture it is repeated mirrored
s32 GetTexelPosition(f32 coordinate, s32 size)
{
    s32 whole = static_cast<s32>(coordinate);
    if (coordinate < whole) {
        whole--;
    }
    const f32 rest = coordinate - whole;
    const s32 position = static_cast<s32>(((whole & 1) != 0 ? 1.0f - rest : rest) * size);
    return position < 0 ? 0 : position < size ? position : size - 1;
}

// --- the model

s32 GetNumberSize(u16 format)
{
    switch (format) {
    case res::NUMBER_FORMAT_S8:
    case res::NUMBER_FORMAT_U8:
        return 1;
    case res::NUMBER_FORMAT_S16:
        return 2;
    case res::NUMBER_FORMAT_F32:
        return 4;
    default:
        return 0;
    }
}

f32 GetNumber(const u8* data, u16 format, s32 index)
{
    switch (format) {
    case res::NUMBER_FORMAT_S8:
        return reinterpret_cast<const s8*>(data)[index];
    case res::NUMBER_FORMAT_U8:
        return data[index];
    case res::NUMBER_FORMAT_S16:
        return reinterpret_cast<const s16*>(data)[index];
    default:
        return reinterpret_cast<const f32*>(data)[index];
    }
}

void ReadVector(f32 (&out)[4], const res::ResVertexStreamData& stream, const u8* vertex)
{
    for (s32 i = 0; i < 4; i++) {
        out[i] = i < stream.dimension ? GetNumber(vertex + stream.offset, stream.format, i) * stream.scale : 1.0f;
    }
}

struct VertexReader
{
    res::ResVertexStreamData streams[res::ResVertexStreamData::USAGE_TEX_COORD_0 + 1]; // (dimension 0: there is none)
    s32 stride;
    s32 num;
    u32 offset; // of the data, in the file
    s32 size;
};

// Reads a small part of the file. In the files of the game all parts of a model lie together, so what is behind the part
// is read with it. (a mod can have them anywhere)
bool ReadPart(ssys::ma::File* file, u32 offset, void* part, s32 size)
{
    Work& work = *s_pWork;
    if (work.windowSize == 0 || offset < work.windowOffset ||
        offset - work.windowOffset > static_cast<u32>(work.windowSize - size)) {
        work.windowSize = 0;
        if (!ReadAt(file, offset, work.window, WINDOW_SIZE)) {
            // (at the end of the file)
            return ReadAt(file, offset, part, size);
        }
        work.windowOffset = offset;
        work.windowSize = WINDOW_SIZE;
    }
    std::memcpy(part, work.window + (offset - work.windowOffset), size);
    return true;
}

// Reads what the list at the place listOffset of the file points to, and returns its place (0: there is none).
template <typename T>
u32 ReadItem(ssys::ma::File* file, u32 listOffset, s32 index, T* item)
{
    res::ResPointerList list;
    if (!ReadPart(file, listOffset, &list, sizeof(list)) || index >= list.count || list.items.offset == 0) {
        return 0;
    }
    const u32 pointerOffset =
        listOffset + offsetof(res::ResPointerList, items) + list.items.offset + index * sizeof(nw::ut::Offset);
    nw::ut::Offset pointer;
    if (!ReadPart(file, pointerOffset, &pointer, sizeof(pointer)) || pointer.offset == 0 ||
        !ReadPart(file, pointerOffset + pointer.offset, item, sizeof(*item))) {
        return 0;
    }
    return pointerOffset + pointer.offset;
}

// (a number that is not whole in the vertex or at an odd address would crash the console)
bool IsReadable(const res::ResVertexStreamData& stream, s32 stride)
{
    const s32 size = GetNumberSize(stream.format);
    return size > 0 && stream.dimension > 0 && stream.dimension <= 4 && stream.offset >= 0 &&
           stream.offset <= stride - stream.dimension * size && stream.offset % size == 0 && stride % size == 0;
}

bool FindVertices(VertexReader* reader, ssys::ma::File* file, u32 shape)
{
    typedef res::ResInterleavedVertexStreamData Buffer;
    typedef res::ResVertexStreamData Stream;
    *reader = VertexReader();
    Buffer buffer;
    const u32 offset = ReadItem(file, shape + offsetof(res::ResShapeData, vertexStreams), 0, &buffer);
    if (offset == 0 || buffer.typeInfo != Buffer::TYPE || buffer.data.offset == 0 || buffer.size > VERTEX_DATA_SIZE ||
        buffer.stride <= 0 || buffer.streams.count > STREAM_MAX) {
        return false;
    }
    for (s32 i = 0; i < buffer.streams.count; i++) {
        Stream stream;
        if (ReadItem(file, offset + offsetof(Buffer, streams), i, &stream) == 0) {
            return false;
        }
        if (stream.usage < sizeof(reader->streams) / sizeof(reader->streams[0])) {
            if (!IsReadable(stream, buffer.stride)) {
                return false;
            }
            reader->streams[stream.usage] = stream;
        }
    }
    reader->offset = offset + offsetof(Buffer, data) + buffer.data.offset;
    reader->size = buffer.size;
    reader->stride = buffer.stride;
    reader->num = reader->size / reader->stride;
    return reader->num > 0 && reader->num <= VERTEX_MAX && reader->streams[Stream::USAGE_POSITION].dimension > 0 &&
           reader->streams[Stream::USAGE_TEX_COORD_0].dimension > 0;
}

// turns the vertices into the view of the picture
void ReadVertices(const VertexReader& reader, const View& view)
{
    typedef res::ResVertexStreamData Stream;
    for (s32 i = 0; i < reader.num; i++) {
        const u8* data = s_pWork->vertexData + i * reader.stride;
        Vertex& vertex = s_pWork->vertices[i];
        f32 vector[4];
        ReadVector(vector, reader.streams[Stream::USAGE_POSITION], data);
        // (the place of the shape does not matter: the picture is centered)
        vertex.x = view.cosYaw * vector[0] + view.sinYaw * vector[2];
        const f32 depth = view.cosYaw * vector[2] - view.sinYaw * vector[0];
        vertex.y = view.cosPitch * vector[1] - view.sinPitch * depth;
        vertex.z = view.sinPitch * vector[1] + view.cosPitch * depth;

        ReadVector(vector, reader.streams[Stream::USAGE_TEX_COORD_0], data);
        vertex.u = vector[0];
        vertex.v = 1.0f - vector[1];

        vertex.light = 1.0f;
        if (reader.streams[Stream::USAGE_NORMAL].dimension > 0) {
            ReadVector(vector, reader.streams[Stream::USAGE_NORMAL], data);
            const f32 x = view.cosYaw * vector[0] + view.sinYaw * vector[2];
            const f32 front = view.cosYaw * vector[2] - view.sinYaw * vector[0];
            const f32 y = view.cosPitch * vector[1] - view.sinPitch * front;
            const f32 z = view.sinPitch * vector[1] + view.cosPitch * front;
            const f32 light = x * LIGHT_X + y * LIGHT_Y + z * LIGHT_Z;
            vertex.light = LIGHT_BASE + LIGHT_RANGE * (light > 0.0f ? light : 0.0f);
        }
        if (reader.streams[Stream::USAGE_COLOR].dimension > 0) {
            // (the shadows of the model)
            ReadVector(vector, reader.streams[Stream::USAGE_COLOR], data);
            vertex.light *= vector[3];
        }
    }
}

s32 GetVertexIndex(s32 index)
{
    return s_pWork->isWideIndex ? reinterpret_cast<const u16*>(s_pWork->indices)[index] : s_pWork->indices[index];
}

// in the middle, on the bottom of the picture and as large as it should be
void FitVertices(s32 vertexNum, f32 size)
{
    Vertex* vertices = s_pWork->vertices;
    f32 left = vertices[0].x;
    f32 right = left;
    f32 bottom = vertices[0].y;
    f32 top = bottom;
    for (s32 i = 1; i < vertexNum; i++) {
        const Vertex& vertex = vertices[i];
        left = vertex.x < left ? vertex.x : left;
        right = vertex.x > right ? vertex.x : right;
        bottom = vertex.y < bottom ? vertex.y : bottom;
        top = vertex.y > top ? vertex.y : top;
    }
    const f32 extent = right - left > top - bottom ? right - left : top - bottom;
    const f32 scale = size * (PICTURE_SIZE - PICTURE_BORDER) * SAMPLES / extent;
    const f32 middle = (left + right) * 0.5f;
    for (s32 i = 0; i < vertexNum; i++) {
        Vertex& vertex = vertices[i];
        vertex.x = (vertex.x - middle) * scale + CANVAS_SIZE / 2;
        vertex.y = CANVAS_SIZE - BOTTOM_BORDER * SAMPLES - (vertex.y - bottom) * scale;
        vertex.z *= scale * DEPTH_SCALE;
    }
}

// --- the file

bool IsName(const char* name, const char* other)
{
    while (*name != 0 && *name == *other) {
        name++;
        other++;
    }
    return *name == *other;
}

// The place of what has the name in the dictionary at the place infoOffset of the file (0: not found). All names of a file
// lie together.
u32 FindInDictionary(ssys::ma::File* file, u32 infoOffset, const char* name)
{
    res::ResDicInfo info;
    if (!ReadAt(file, infoOffset, &info, sizeof(info))) {
        return 0;
    }
    const u32 entries = infoOffset + offsetof(res::ResDicInfo, dic) + info.dic.offset + DICTIONARY_HEAD_SIZE;
    const s32 size = info.count * sizeof(DictionaryEntry);
    if (info.count > DICTIONARY_MAX || !ReadAt(file, entries, s_pWork->dictionary, size)) {
        return 0;
    }
    const DictionaryEntry* entry = reinterpret_cast<const DictionaryEntry*>(s_pWork->dictionary);
    u32 first = 0xFFFFFFFF;
    u32 last = 0;
    for (s32 i = 0; i < info.count; i++) {
        const u32 offset = entries + i * sizeof(DictionaryEntry) + offsetof(DictionaryEntry, name) + entry[i].name;
        first = offset < first ? offset : first;
        last = offset > last ? offset : last;
    }
    // (behind the names there is always more of the file)
    const s32 namesSize = last + NAME_SIZE - first;
    if (namesSize > NAMES_SIZE || !ReadAt(file, first, s_pWork->names, namesSize)) {
        return 0;
    }
    for (s32 i = 0; i < info.count; i++) {
        const u32 offset = entries + i * sizeof(DictionaryEntry);
        if (IsName(s_pWork->names + (offset + offsetof(DictionaryEntry, name) + entry[i].name - first), name)) {
            return offset + offsetof(DictionaryEntry, data) + entry[i].data;
        }
    }
    return 0;
}

bool ReadTexture(ssys::ma::File* file, const Model& model)
{
    Work& work = *s_pWork;
    if (work.texture == model.texture && work.season == model.season) {
        return true;
    }
    work.texture = NULL;
    const u32 offset = FindInDictionary(file, offsetof(res::ResGraphicsFileData, textures), model.texture);
    res::ResImageTextureData texture;
    if (offset == 0 || !ReadAt(file, offset, &texture, sizeof(texture)) ||
        texture.format != res::ResImageTextureData::FORMAT_ETC1A4) {
        return false;
    }
    const u32 imageOffset = offset + offsetof(res::ResImageTextureData, image) + texture.image.offset;
    res::ResImageData image;
    if (!ReadAt(file, imageOffset, &image, sizeof(image))) {
        return false;
    }
    // (a byte for each texel; the smaller copies behind the image are not needed)
    const s32 size = image.width * image.height;
    if (image.width > TEXTURE_SIZE || image.height > TEXTURE_SIZE || size > TEXTURE_SIZE ||
        !ReadAt(file, imageOffset + offsetof(res::ResImageData, data) + image.data.offset, work.texels, size)) {
        return false;
    }
    work.textureWidth = image.width;
    work.textureHeight = image.height;
    work.texture = model.texture;
    work.season = model.season;
    return true;
}

// (each model is one shape with one list of triangles)
bool ReadModel(VertexReader* reader, ssys::ma::File* file, u32 model)
{
    Work& work = *s_pWork;
    // (the dictionary was in the same memory)
    work.windowSize = 0;
    res::ResShapeData shape;
    res::ResPrimitiveSetData primitiveSet;
    res::ResPrimitiveData primitive;
    res::ResIndexStreamData indices;
    const u32 shapeOffset = ReadItem(file, model + offsetof(res::ResModelData, shapes), 0, &shape);
    u32 offset = shapeOffset;
    if (offset != 0) {
        offset = ReadItem(file, offset + offsetof(res::ResShapeData, primitiveSets), 0, &primitiveSet);
    }
    if (offset != 0) {
        offset = ReadItem(file, offset + offsetof(res::ResPrimitiveSetData, primitives), 0, &primitive);
    }
    if (offset != 0) {
        offset = ReadItem(file, offset + offsetof(res::ResPrimitiveData, indexStreams), 0, &indices);
    }
    if (offset == 0 || indices.mode != res::ResIndexStreamData::MODE_TRIANGLES || indices.data.offset == 0 ||
        indices.size > INDEX_DATA_SIZE || !FindVertices(reader, file, shapeOffset) ||
        !ReadAt(file, reader->offset, work.vertexData, reader->size) ||
        !ReadAt(file, offset + offsetof(res::ResIndexStreamData, data) + indices.data.offset, work.indices, indices.size)) {
        return false;
    }
    work.isWideIndex = indices.format == res::NUMBER_FORMAT_U16;
    work.indexNum = work.isWideIndex ? indices.size / 2 : indices.size;
    for (s32 i = 0; i < work.indexNum; i++) {
        if (GetVertexIndex(i) >= reader->num) {
            return false;
        }
    }
    return true;
}

bool Setup(const Model& model)
{
    Work& work = *s_pWork;
    sead::FixedSafeString<32> path;
    path.format("Fg/Bcres/Season%02d.bcres", model.season);
    ssys::ma::File file;
    if (!file.Open(path) || !ReadTexture(&file, model)) {
        return false;
    }
    const u32 offset = FindInDictionary(&file, offsetof(res::ResGraphicsFileData, models), model.name);
    VertexReader reader;
    if (offset == 0 || !ReadModel(&reader, &file, offset)) {
        return false;
    }
    work.index = 0;
    ReadVertices(reader, model.view);
    FitVertices(reader.num, model.size);
    std::memset(work.colors, 0, sizeof(work.colors));
    for (s16& depth : work.depths) {
        depth = DEPTH_FAR;
    }
    return true;
}

// --- drawing

s32 ClampToCanvas(f32 value)
{
    return value < 0.0f ? 0 : value > CANVAS_SIZE - 1 ? CANVAS_SIZE - 1 : static_cast<s32>(value);
}

f32 Min(f32 a, f32 b, f32 c)
{
    const f32 least = a < b ? a : b;
    return least < c ? least : c;
}

f32 Max(f32 a, f32 b, f32 c)
{
    const f32 most = a > b ? a : b;
    return most > c ? most : c;
}

// returns the samples it has tested
s32 DrawTriangle(const Vertex& a, const Vertex& b, const Vertex& c)
{
    const f32 area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
    if (area > -AREA_MIN && area < AREA_MIN) {
        return 0;
    }
    const s32 width = s_pWork->textureWidth;
    const s32 height = s_pWork->textureHeight;
    const s32 left = ClampToCanvas(Min(a.x, b.x, c.x));
    const s32 right = ClampToCanvas(Max(a.x, b.x, c.x) + 1.0f);
    const s32 top = ClampToCanvas(Min(a.y, b.y, c.y));
    const s32 bottom = ClampToCanvas(Max(a.y, b.y, c.y) + 1.0f);
    // how much of b and c is in a sample, and how it changes from sample to sample
    const f32 stepB = (c.y - a.y) / area;
    const f32 stepC = -(b.y - a.y) / area;
    for (s32 y = top; y <= bottom; y++) {
        const f32 distanceX = left + 0.5f - a.x;
        const f32 distanceY = y + 0.5f - a.y;
        f32 rateB = (distanceX * (c.y - a.y) - (c.x - a.x) * distanceY) / area;
        f32 rateC = ((b.x - a.x) * distanceY - distanceX * (b.y - a.y)) / area;
        s32 sample = y * CANVAS_SIZE + left;
        for (s32 x = left; x <= right; x++, sample++, rateB += stepB, rateC += stepC) {
            const f32 rateA = 1.0f - rateB - rateC;
            if (rateA < 0.0f || rateB < 0.0f || rateC < 0.0f) {
                continue;
            }
            const s32 depth = static_cast<s32>(rateA * a.z + rateB * b.z + rateC * c.z);
            if (depth <= s_pWork->depths[sample]) {
                continue;
            }
            const s32 texelX = GetTexelPosition(rateA * a.u + rateB * b.u + rateC * c.u, width);
            const s32 texelY = GetTexelPosition(rateA * a.v + rateB * b.v + rateC * c.v, height);
            const Color texel = GetTexel(s_pWork->texels, width, texelX, texelY);
            if (texel.a < ALPHA_MIN) {
                continue;
            }
            const f32 light = rateA * a.light + rateB * b.light + rateC * c.light;
            Color& color = s_pWork->colors[sample];
            color.r = ClampColor(static_cast<s32>(texel.r * light));
            color.g = ClampColor(static_cast<s32>(texel.g * light));
            color.b = ClampColor(static_cast<s32>(texel.b * light));
            color.a = 255;
            s_pWork->depths[sample] = depth;
        }
    }
    return (bottom - top + 1) * (right - left + 1);
}

bool DrawTriangles()
{
    Work& work = *s_pWork;
    for (s32 tested = 0; work.index + 2 < work.indexNum; work.index += 3) {
        if (tested >= WORK_PER_FRAME) {
            return false;
        }
        tested += DrawTriangle(work.vertices[GetVertexIndex(work.index)], work.vertices[GetVertexIndex(work.index + 1)],
                               work.vertices[GetVertexIndex(work.index + 2)]);
    }
    return true;
}

// the average of the samples of a pixel
leaf::CatalogPixel GetPixel(s32 x, s32 y)
{
    s32 r = 0;
    s32 g = 0;
    s32 b = 0;
    s32 num = 0;
    for (s32 i = 0; i < SAMPLES * SAMPLES; i++) {
        const Color& color = s_pWork->colors[(y * SAMPLES + i / SAMPLES) * CANVAS_SIZE + x * SAMPLES + i % SAMPLES];
        if (color.a != 0) {
            r += color.r;
            g += color.g;
            b += color.b;
            num++;
        }
    }
    if (num < COVER_MIN) {
        return leaf::CatalogPixel();
    }
    // (a division by a variable is a function of the game)
    const f32 rate = 1.0f / num;
    leaf::CatalogPixel pixel;
    pixel.r = static_cast<u8>(r * rate);
    pixel.g = static_cast<u8>(g * rate);
    pixel.b = static_cast<u8>(b * rate);
    pixel.a = 255;
    return pixel;
}

// The pictures of the game have a dark edge. Its pixels stay transparent for this until the end: they must not get an edge
// themselves.
leaf::CatalogPixel GetOutline(const leaf::CatalogPixel* pixels, s32 x, s32 y)
{
    const s32 NEIGHBOURS[][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    f32 r = 0.0f;
    f32 g = 0.0f;
    f32 b = 0.0f;
    s32 num = 0;
    for (const s32(&neighbour)[2] : NEIGHBOURS) {
        const s32 nextX = x + neighbour[0];
        const s32 nextY = y + neighbour[1];
        if (nextX < 0 || nextX >= PICTURE_SIZE || nextY < 0 || nextY >= PICTURE_SIZE) {
            continue;
        }
        const leaf::CatalogPixel& pixel = pixels[nextY * PICTURE_SIZE + nextX];
        if (pixel.a == 255) {
            r += pixel.r;
            g += pixel.g;
            b += pixel.b;
            num++;
        }
    }
    leaf::CatalogPixel outline = leaf::CatalogPixel();
    if (num > 0) {
        const f32 rate = OUTLINE_BRIGHTNESS / num;
        outline.r = static_cast<u8>(r * rate);
        outline.g = static_cast<u8>(g * rate);
        outline.b = static_cast<u8>(b * rate);
        outline.a = 254;
    }
    return outline;
}

void Finish(leaf::CatalogPixel* pixels)
{
    for (s32 y = 0; y < PICTURE_SIZE; y++) {
        for (s32 x = 0; x < PICTURE_SIZE; x++) {
            pixels[y * PICTURE_SIZE + x] = GetPixel(x, y);
        }
    }
    for (s32 y = 0; y < PICTURE_SIZE; y++) {
        for (s32 x = 0; x < PICTURE_SIZE; x++) {
            leaf::CatalogPixel& pixel = pixels[y * PICTURE_SIZE + x];
            if (pixel.a == 0) {
                pixel = GetOutline(pixels, x, y);
            }
        }
    }
}

bool PrepareWork()
{
    if (s_pWork != NULL) {
        return true;
    }
    s_pHeap = sead::HeapMgr::s_pInstance->getCurrentHeap();
    s_pWork = static_cast<Work*>(s_pHeap->tryAlloc(sizeof(Work), alignof(Work)));
    if (s_pWork == NULL) {
        return false;
    }
    s_pWork->isDrawing = false;
    s_pWork->texture = NULL;
    return true;
}
} // namespace

bool Draw(const Model& model, leaf::CatalogPixel* pixels)
{
    const bool hasWork = PrepareWork();
    if (hasWork && !s_pWork->isDrawing) {
        s_pWork->isDrawing = Setup(model);
    }
    if (!hasWork || !s_pWork->isDrawing) {
        std::memset(pixels, 0, PICTURE_SIZE * PICTURE_SIZE * sizeof(leaf::CatalogPixel));
        return true;
    }
    if (!DrawTriangles()) {
        return false;
    }
    Finish(pixels);
    s_pWork->isDrawing = false;
    return true;
}

void End()
{
    if (s_pWork != NULL) {
        s_pHeap->free(s_pWork);
        s_pWork = NULL;
    }
}
} // namespace modelpicture
