#include "town/dGrass.h"

#include "Bs/dBsOutdoorViewMgr.h"
#include "Sv/dSvGardenPlus.h"
#include "common/dState.h"
#include "env/dEnvironment.h"
#include "g3d/dResourceLoader.h"
#include "sead/seadHeapMgr.h"
#include "ssys/ma/dFileData.h"
#include "stage/stage_Api.h"

namespace grass {
namespace {
namespace res = nw::gfx::res;

const s32 TYPE_NUM = 3;
const s32 SEASON_NUM = 10;
const char* const TEXTURE = "tex_grass";
// the graphics chip copies the picture with the next drawn frames (2 would do)
const s32 COPY_FRAMES = 8;
const s32 FILE_ALIGNMENT = 0x80;
// more than a file (0xDE00)
const u32 FREE_MIN = 0x10000;

// The file with the new picture. (Not a FileData: a global object must not have a destructor. All 0 is an empty one.)
alignas(ssys::ma::FileData) u8 s_FileMemory[sizeof(ssys::ma::FileData)];
s32 s_CopyFrames;
bool s_IsWaiting; // a type was chosen while the file before was still needed

ssys::ma::FileData& GetFile()
{
    return *reinterpret_cast<ssys::ma::FileData*>(s_FileMemory);
}

res::ResImageData* FindImage(res::ResGraphicsFileData* file, u32* format)
{
    if (file == NULL) {
        return NULL;
    }
    const nw::ut::ResDicPatricia textures(file->textures.dic.To<nw::ut::ResDicPatricia::Data>());
    res::ResImageTextureData* texture = static_cast<res::ResImageTextureData*>(textures.GetData(TEXTURE));
    if (texture == NULL || texture->typeInfo != res::ResImageTextureData::TYPE_IMAGE) {
        return NULL;
    }
    *format = texture->format;
    return texture->image.To<res::ResImageData>();
}

bool CopyPicture()
{
    g3d::ResourceLoader* shown = Func1502A8(g_pOutdoorViewMgr);
    u32 oldFormat = 0;
    u32 newFormat = 0;
    res::ResImageData* oldImage = shown != NULL ? FindImage(shown->m_pGraphicsFile, &oldFormat) : NULL;
    res::ResImageData* newImage = FindImage(reinterpret_cast<res::ResGraphicsFileData*>(GetFile().m_pData), &newFormat);
    if (oldImage == NULL || newImage == NULL || oldImage->pLocationAddress == NULL || newImage->size == 0 ||
        oldImage->size != newImage->size || oldFormat != newFormat) {
        return false;
    }
    if (oldImage->locationArea != res::ResImageTextureData::AREA_VRAM_A &&
        oldImage->locationArea != res::ResImageTextureData::AREA_VRAM_B) {
        return false;
    }
    res::g_pAddVramDmaCommand(newImage->data.To<void>(), oldImage->pLocationAddress, newImage->size);
    return true;
}

// The game loads the picture of the type with the place. The files of the types differ only in this picture, so the
// one in the VRAM is replaced. false: the old one stays until the place is loaded again.
bool Show()
{
    if (!stage::IsKind(stage::KIND_VILLAGE, stage::GetCurrent())) {
        // (inside: the town is loaded when the player goes out)
        return true;
    }
    if (g_pOutdoorViewMgr == NULL) {
        return false;
    }
    ssys::ma::FileData& file = GetFile();
    if (file.m_pData != NULL) {
        s_IsWaiting = true;
        return true;
    }
    const s32 type = Get();
    const s32 season = env::GetCurrentSeasonValue(env::SEASON_COLUMN_GROUND);
    sead::Heap* heap = sead::HeapMgr::s_pInstance->getCurrentHeap();
    if (type < 0 || type >= TYPE_NUM || season < 0 || season >= SEASON_NUM || heap == NULL ||
        heap->getMaxAllocatableSize(FILE_ALIGNMENT) < FREE_MIN) {
        return false;
    }
    char path[] = "Bg/Outdoor/Textures/grassA/season00.bcres";
    path[sizeof("Bg/Outdoor/Textures/grass") - 1] = 'A' + type;
    path[sizeof("Bg/Outdoor/Textures/grassA/season0") - 1] = '0' + season;
    if (!file.Load(path, heap, FILE_ALIGNMENT)) {
        return false;
    }
    if (!CopyPicture()) {
        file.Unload();
        return false;
    }
    s_CopyFrames = COPY_FRAMES;
    return true;
}
} // namespace

s32 Get()
{
    SvGardenPlus* garden = GetGardenPlus();
    return garden != NULL ? garden->data.townData.townMap.townGrassType : 0;
}

leaf::Message Set(s32 type)
{
    const leaf::Message message = state::CheckOwnTown();
    if (!message.IsNone()) {
        return message;
    }
    GetGardenPlus()->data.townData.townMap.townGrassType = type;
    return Show() ? leaf::Message(NULL) : leaf::Info("GrassShape_Later_Text");
}

void Update()
{
    if (GetFile().m_pData == NULL || --s_CopyFrames > 0) {
        return;
    }
    GetFile().Unload();
    if (s_IsWaiting) {
        s_IsWaiting = false;
        Show();
    }
}
} // namespace grass
