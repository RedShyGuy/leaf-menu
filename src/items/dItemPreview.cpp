#include "items/dItemPreview.h"

#include "Sv/dSvFgNameId.h"
#include "fgobj/dObjectExe.h"
#include "field/dFdInfo.h"
#include "items/dItemObject.h"
#include "nn/gx/gx_Command.h"

namespace itempreview {
namespace {
const u8 ALPHA = 140; // (from 128 on, the game hides what is behind: a tree does not shine through itself)

// the item itself and the fruit on it
const s32 PART_NUM = 1 + itemobject::TREE_FRUIT_NUM;
const s32 OBJECT_NUM = UNIT_NUM * PART_NUM;
// more would make the game stutter
const u32 NEW_NUM_MAX = 8;

// the ids of the game are addresses, so they are below this. (the flags are in it too: they are the number of a design)
const u32 ID_FIRST = 0x80000000;
const u32 ID_FLAGS_SHIFT = 8;
const u32 ID_TILE_FIRST = 0xC0000000;
static_assert(OBJECT_NUM <= 1 << ID_FLAGS_SHIFT, "too many objects for their ids");

// A tile is the flat model of a design, in one colour. (below an alpha of 128 it hides nothing)
const u8 TILE_ALPHA = 110;
const f32 TILE_SCALE = 0.9f; // a little gap between two of them
const f32 TILE_HEIGHT = 2.0f; // (above a design: at the same height both would flicker)
// The fifth of the six stages that make the colour of a pixel gives only this colour. The game uses the sixth for the alpha.
const u32 TILE_COMMANDS[] = {
    0x000E000E, // both sources: the colour below
    0x804F00F0, // the first register (GPUREG_TEXENV4_SOURCE), and four more follow
    0x00000000, // the colour as it is
    0x00000000, // only the first source
    0xFFE68C3C, // the colour (alpha, blue, green, red)
    0x00000000, // not brighter
};
fgobj::ObjectExe::DrawFunc s_pDrawDesign;

struct Object
{
    SvFgName item;
    nn::math::VEC3 position;
    nn::math::VEC3 scale;
    s32 id;
};

// what is shown in a frame: an item or tiles
struct Set
{
    SvFgName item;
    const Unit* units;
    s32 unitNum;
    bool isTiles;
    u32 firstId;
};

void DrawTile(fgobj::ObjectExe* object, nw::gfx::MeshRenderer* renderer)
{
    // (this sets a texture that is really there)
    s_pDrawDesign(object, renderer);
    nngxAdd3DCommand(TILE_COMMANDS, sizeof(TILE_COMMANDS), true);
}

void MakeTile(Object* object, const Unit& unit)
{
    nn::math::VEC3& position = object->position;
    FdInfo::ToCenterWorldWithUnitHeight(&position, unit.x, unit.z);
    const f32 surface = FdInfo::GetSurfaceHeight(position, FIELD_NAME_CURRENT);
    position.y = (surface > position.y ? surface : position.y) + TILE_HEIGHT;
    object->scale = nn::math::VEC3(TILE_SCALE, 1.0f, TILE_SCALE);
}

// first all items, then their fruit (false: there is no such part)
bool Make(Object* object, const Set& set, s32 index)
{
    const SvFgName& item = set.item;
    const Unit* units = set.units;
    const s32 unit = index % UNIT_NUM;
    const s32 part = index / UNIT_NUM;
    if (unit >= set.unitNum) {
        return false;
    }
    if (set.isTiles) {
        object->item = item;
        object->id = static_cast<s32>(set.firstId + index);
        MakeTile(object, units[unit]);
        return part == 0;
    }
    fgobj::GetObjectPosition(&object->position, item, units[unit].x, units[unit].z, false);
    object->item = item;
    object->scale = nn::math::VEC3(1.0f, 1.0f, 1.0f);
    object->id = static_cast<s32>(set.firstId + index);
    if (part == 0) {
        object->position.y += item.id == item::ID_PATTERN ? TILE_HEIGHT : 0.0f;
        return true;
    }
    itemobject::TreeFruit fruit;
    if (!itemobject::GetTreeFruit(&fruit, item, part - 1)) {
        return false;
    }
    object->item = SvFgName(fruit.item);
    object->position.x += fruit.offset.x;
    object->position.y += fruit.offset.y;
    object->position.z += fruit.offset.z;
    object->scale.x = fruit.isMirrored ? -1.0f : 1.0f;
    return true;
}

bool Refresh(fgobj::ObjectExe* shown, const Object& object)
{
    if (!shown->Refresh(&object.item, &object.position, &object.scale, object.id)) {
        return false;
    }
    shown->m_UnitPosition = object.position;
    return true;
}

// false: there is no room for it
bool Create(const Object& object, bool isTile)
{
    if (!fgobj::PlaceOther(object.item, &object.position, &object.scale, object.id, 0.0f, false, false, 0, false)) {
        return false;
    }
    for (fgobj::ObjectExe* shown = fgobj::s_pProc->m_pFirstExeObject; shown != NULL; shown = shown->m_pNext) {
        if (Refresh(shown, object)) {
            shown->m_Flags |= fgobj::ObjectExe::FLAG_ALPHA | fgobj::ObjectExe::FLAG_TRANSLUCENT;
            shown->m_Alpha = isTile ? TILE_ALPHA : ALPHA;
            if (isTile) {
                s_pDrawDesign = shown->m_pDrawFunc;
                shown->m_pDrawFunc = DrawTile;
            }
            shown->m_Unk0x114 = object.id;
            break;
        }
    }
    return true;
}

void ShowSet(const Set& set)
{
    if (fgobj::s_pProc == NULL || set.item.id == SvFgName::ID_EMPTY) {
        return;
    }
    Object object = {set.item, nn::math::VEC3(0.0f, 0.0f, 0.0f), nn::math::VEC3(1.0f, 1.0f, 1.0f), 0};
    bool isShown[OBJECT_NUM] = {};
    for (fgobj::ObjectExe* shown = fgobj::s_pProc->m_pFirstExeObject; shown != NULL; shown = shown->m_pNext) {
        const s32 index = static_cast<u32>(shown->m_Unk0x114) - set.firstId;
        if (index >= 0 && index < OBJECT_NUM && Make(&object, set, index) && Refresh(shown, object)) {
            isShown[index] = true;
        }
    }
    u32 newNum = 0;
    for (s32 i = 0; i < OBJECT_NUM && newNum < NEW_NUM_MAX; i++) {
        if (isShown[i] || !Make(&object, set, i)) {
            continue;
        }
        if (!Create(object, set.isTiles)) {
            return;
        }
        newNum++;
    }
}
} // namespace

void Show(const SvFgName& item, const Unit* units, s32 unitNum)
{
    ShowSet({item, units, unitNum, false, ID_FIRST | static_cast<u32>(item.flags) << ID_FLAGS_SHIFT});
}

void ShowTiles(const Unit* units, s32 unitNum)
{
    ShowSet({SvFgName(item::ID_PATTERN), units, unitNum, true, ID_TILE_FIRST});
}
} // namespace itempreview
