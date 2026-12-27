#include "town/dGrassEditor.h"

#include <cstring>

#include "Bs/dBsOutdoorViewMgr.h"
#include "Other/dTextureImage.h"
#include "Sv/dSvGardenPlus.h"
#include "common/dFieldSize.h"
#include "common/dFieldSquare.h"
#include "common/dState.h"
#include "field/dFdInfo.h"
#include "field/dField.h"
#include "fgobj/dObjectExe.h"
#include "fgobj/fgobj_Api.h"
#include "g3d/dResourceLoader.h"
#include "items/dItemPreview.h"
#include "stage/stage_Api.h"

namespace grasseditor {
namespace {
using namespace fieldsize;
using fieldsquare::Unit;
static_assert(leaf::Painter::SIZE_LARGEST * leaf::Painter::SIZE_LARGEST == itempreview::UNIT_NUM, "a wrong number of units");

// a unit of the town is a pixel of the picture
const u32 PICTURE_SIZE = 128;
static_assert(PICTURE_SIZE * PICTURE_SIZE == SvTownMap::GRASS_SIZE, "a wrong size of the picture");
// (the graphics chip takes only some copies in one frame; the largest square lies on 4 acres)
const s32 COPY_NUM_MAX = 4;

// the acres whose copy of the picture is old
bool s_IsOld[ACRE_NUM_Z][ACRE_NUM_X];

constexpr leaf::PaintValue VALUES[] = {
    {"Grass_Full", 0x6FBF4A, 0x57A838}, {"Grass_LittleWorn", 0x8DBB52, 0x78A53F}, {"Grass_Worn", 0xADB45F, 0x99A04B},
    {"Grass_VeryWorn", 0xC5AC6C, 0xB39957}, {"Grass_Bare", 0xD3AB78, 0xC29762},
};
const s32 GRASS_FULL = 255;
const s32 GRASS[] = {GRASS_FULL, 191, 128, 64, 0};
const s32 VALUE_NUM = sizeof(GRASS) / sizeof(GRASS[0]);
static_assert(sizeof(VALUES) / sizeof(VALUES[0]) == VALUE_NUM, "a value without its grass");

TextureImage8 GetPicture()
{
    return TextureImage8(GetGardenPlus()->data.townData.townMap.grass, PICTURE_SIZE, PICTURE_SIZE);
}

// the picture in the model of an acre (NULL: it is not loaded)
nw::gfx::res::ResImageData* FindImage(Field* field, s32 acreX, s32 acreZ)
{
    namespace res = nw::gfx::res;
    const BgInfo* acre = field->GetBg(acreX, acreZ);
    res::ResGraphicsFileData* file = g_pOutdoorViewMgr->GetGroundModels()->GetLoader(acreX, acreZ)->m_pGraphicsFile;
    if (acre == NULL || file == NULL) {
        return NULL;
    }
    const nw::ut::ResDicPatricia textures(file->textures.dic.To<nw::ut::ResDicPatricia::Data>());
    res::ResImageTextureData* texture =
        static_cast<res::ResImageTextureData*>(textures.GetData(GetBgNameString(acre->name)));
    if (texture == NULL || texture->typeInfo != res::ResImageTextureData::TYPE_IMAGE) {
        return NULL;
    }
    res::ResImageData* image = texture->image.To<res::ResImageData>();
    const bool isPicture = image != NULL && image->width == PICTURE_SIZE && image->height == PICTURE_SIZE &&
                           image->pLocationAddress != NULL &&
                           (image->locationArea == res::ResImageTextureData::AREA_VRAM_A ||
                            image->locationArea == res::ResImageTextureData::AREA_VRAM_B);
    return isPicture ? image : NULL;
}

// The unit is drawn with its new grass. The game copies the whole picture for every acre when the place is loaded.
void MarkOld(const Unit& unit)
{
    // (at the edge of an acre the one beside it shows a bit of the unit too)
    for (s32 z = unit.z - 1; z <= unit.z + 1; z++) {
        for (s32 x = unit.x - 1; x <= unit.x + 1; x++) {
            if (x >= 0 && x < SIZE_X && z >= 0 && z < SIZE_Z) {
                s_IsOld[z / ACRE_SIZE][x / ACRE_SIZE] = true;
            }
        }
    }
}

// the most grass that can grow there (0: none)
s32 GetLimit(const Unit& unit)
{
    return GetAttribute89155C(FdInfo::GetAttribute(unit.x, unit.z, FIELD_NAME_TOWN));
}

leaf::Message Check()
{
    const leaf::Message message = state::CheckOwnTown();
    if (!message.IsNone()) {
        return message;
    }
    if (!fieldsquare::IsHere() || !stage::IsKind(stage::KIND_VILLAGE, stage::GetCurrent())) {
        return leaf::Warning("Grass_Outdoor_Text");
    }
    return NULL;
}

void Begin()
{
    fieldsquare::Begin(false);
}

bool PaintUnit(TextureImage8* picture, const Unit& unit, s32 value)
{
    const s32 limit = GetLimit(unit);
    if (limit == 0) {
        return false;
    }
    picture->SetPixel(unit.x, unit.z, GRASS[value] < limit ? GRASS[value] : limit);
    MarkOld(unit);
    return true;
}

void Update(s32 size)
{
    // (the place can end while the window is still there)
    const Field* field = FdInfo::GetCurrentField();
    if (!fieldsquare::IsHere() || field == NULL) {
        return;
    }
    fieldsquare::UpdateCamera();
    fgobj::SetUnk94FE5C();
    Unit units[itempreview::UNIT_NUM];
    s32 unitNum = 0;
    for (s32 i = 0; i < size * size; i++) {
        const Unit unit = fieldsquare::GetUnit(i, size);
        if (field->GetFg(unit.x, unit.z, 0) != NULL) {
            units[unitNum++] = unit;
        }
    }
    itempreview::ShowTiles(units, unitNum);
}

bool Paint(s32 value, s32 size)
{
    const Field* field = FdInfo::GetCurrentField();
    if (!Check().IsNone() || field == NULL) {
        return false;
    }
    TextureImage8 picture = GetPicture();
    bool isPainted = false;
    for (s32 i = 0; i < size * size; i++) {
        const Unit unit = fieldsquare::GetUnit(i, size);
        isPainted = (field->GetFg(unit.x, unit.z, 0) != NULL && PaintUnit(&picture, unit, value)) || isPainted;
    }
    return isPainted;
}

s32 Pick()
{
    const Unit& unit = fieldsquare::GetCenter();
    const s32 limit = Check().IsNone() ? GetLimit(unit) : 0;
    if (limit == 0) {
        return leaf::PAINT_NONE;
    }
    // (as much as can grow there is full)
    const s32 grass = GetPicture().GetPixel(unit.x, unit.z) * GRASS_FULL / limit;
    s32 value = 0;
    while (value < VALUE_NUM - 1 && grass < (GRASS[value] + GRASS[value + 1]) / 2) {
        value++;
    }
    return value;
}

void Fill(s32 value)
{
    if (!Check().IsNone()) {
        return;
    }
    TextureImage8 picture = GetPicture();
    for (s32 z = 0; z < SIZE_Z; z++) {
        for (s32 x = 0; x < SIZE_X; x++) {
            PaintUnit(&picture, {x, z}, value);
        }
    }
}
} // namespace

void UpdatePicture()
{
    Field* field = FdInfo::GetCurrentField();
    // (when the place is loaded again, it has the new picture)
    if (g_pOutdoorViewMgr == NULL || field == NULL || !stage::IsKind(stage::KIND_VILLAGE, stage::GetCurrent())) {
        std::memset(s_IsOld, 0, sizeof(s_IsOld));
        return;
    }
    s32 copyNum = 0;
    for (s32 z = 0; z < ACRE_NUM_Z; z++) {
        for (s32 x = 0; x < ACRE_NUM_X; x++) {
            if (!s_IsOld[z][x]) {
                continue;
            }
            if (copyNum == COPY_NUM_MAX) {
                return;
            }
            s_IsOld[z][x] = false;
            nw::gfx::res::ResImageData* image = FindImage(field, x, z);
            if (image != NULL) {
                nw::gfx::res::g_pAddVramDmaCommand(GetGardenPlus()->data.townData.townMap.grass, image->pLocationAddress,
                                                   SvTownMap::GRASS_SIZE);
                copyNum++;
            }
        }
    }
}

constexpr leaf::Painter PAINTER = leaf::Painter(VALUES, Check, Begin, fieldsquare::End, Update, fieldsquare::Move, Paint, Pick)
                                      .Fill("Grass_WholeTown", "Grass_WholeTown_Ask", "Grass_WholeTown_Yes", Fill);
} // namespace grasseditor
