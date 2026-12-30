#include "player/dCensus.h"

#include <cstddef>
#include <cstring>

#include "Bs/dBsMenuPassport.h"
#include "Other/dSoPaCaWindowBase.h"
#include "Sv/dSvCensus.h"
#include "Sv/dSvPlayer.h"
#include "common/dSettings.h"
#include "common/dState.h"
#include "leaf/dHook.h"
#include "nn/gx/gx_Api.h"
#include "nw/lyt/lyt_Material.h"
#include "nw/lyt/lyt_Pane.h"
#include "nw/lyt/lyt_TexMap.h"
#include "script/dUiMgr.h"
#include "sead/seadFileDevice.h"
#include "sead/seadFixedSafeString.h"
#include "sead/seadHeap.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/dFile.h"
#include "ssys/ma/lyt/lyt_Api.h"

// the player whose flags say which pages the TPC has
LEAF_HOOK(CensusPlayer, SvPlayer* (*)());
typedef bool ReadWordFunc(script::UiMgr* mgr, script::IWord* word, const char* file, u32 index, u32 isColored);
LEAF_HOOK(CensusHeader, ReadWordFunc*);
LEAF_HOOK(CensusTitle, ReadWordFunc*);
LEAF_HOOK(CensusValueShown, bool (*)(u32 value));

namespace census {
namespace {
// --- the page

// The player for the TPC: only his flags are here, the save stays as it is.
SvPlayerFlags s_Flags;

SvPlayer* OnCensusPlayer()
{
    SvPlayer* player = SvGetCurrentPlayer();
    if (player == NULL || player->playerFlags.canUseCensusMenu) {
        return player;
    }
    // (a guest would see the numbers of the host)
    if (!g_Settings.isCensusShown || !state::IsOwnTown()) {
        // (the TPC opens with the last page)
        if (g_Unknown951014 == BsMenuPassport::WINDOW_CENSUS) {
            g_Unknown951014 = BsMenuPassport::WINDOW_LIFE_SUPPORT;
        }
        return player;
    }
    s_Flags = player->playerFlags;
    s_Flags.canUseCensusMenu = true;
    uptr flags = reinterpret_cast<uptr>(&s_Flags);
    asm("" : "+r"(flags)); // (calculated here: the module cannot have an address in front of its data)
    return reinterpret_cast<SvPlayer*>(flags - offsetof(SvPlayer, playerFlags));
}

// the texts of the game are empty
bool OnCensusHeader(script::UiMgr* mgr, script::IWord* word, const char*, u32, u32 isColored)
{
    return mgr->ReadWordByLabel(word, "LEAF_MAIN", "Census", isColored);
}

// (ours have the numbers that the titles have in the file of the game)
bool OnCensusTitle(script::UiMgr* mgr, script::IWord* word, const char*, u32 index, u32 isColored)
{
    sead::FixedSafeString<16> label;
    label.format("Census_%02u", index);
    return mgr->ReadWordByLabel(word, "LEAF_MAIN", label.getCString(), isColored);
}

bool OnCensusValueShown(u32 value)
{
    // (from the smartphone: that part of the game was never finished, so it is always 0)
    return value != CENSUS_VALUE_SMARTPHONE_TICKETS && IsCensusValueShown(value);
}

// --- the picture on the tab: the game only has an empty one, so it gets the paper and pencil of the notice board

const s32 PICTURE_SIZE = 32;
const u8 PICTURE_FORMAT = 0x0B; // ETC1A4
const u32 PICTURE_DATA_SIZE = PICTURE_SIZE * PICTURE_SIZE;
const s32 TEXTURE_ALIGNMENT = 0x80;
// the graphics chip still draws the last frames when the TPC is gone
const s32 FREE_FRAMES = 10;

// the archive (darc)
struct ArchiveHeader
{
    u32 magic;
    u16 byteOrder;
    u16 headerSize;
    u32 version;
    u32 fileSize;
    u32 tableOffset;
    u32 tableSize;
    u32 dataOffset;
};
ASSERT_SIZE(ArchiveHeader, 0x1C);
struct ArchiveEntry
{
    u32 name : 24; // its place behind the entries
    u32 isFolder : 8;
    u32 offset;
    u32 size; // (the first entry: how many there are)
};
ASSERT_SIZE(ArchiveEntry, 0xC);
// what is behind the data of a picture (bclim)
struct PictureInfo
{
    u8 unk_0x0[0x1C];
    u16 width;
    u16 height;
    u32 format;
    u32 dataSize;
};
ASSERT_SIZE(PictureInfo, 0x28);

const u32 ARCHIVE_MAGIC = 0x63726164; // "darc"
const u32 TABLE_SIZE_MAX = 0x2000;

u8* s_pPicture;
const BsMenuPassport* s_pMenu;
s32 s_ClosedFrames;

sead::Heap* GetHeap()
{
    return ssys::ma::lyt::GetDeviceAllocator()->m_pHeap;
}

bool ReadAt(ssys::ma::File* file, u32 offset, void* buffer, u32 size)
{
    return file->m_pDevice->trySeek(&file->m_Handle, offset, sead::FileDevice::SEEK_ORIGIN_BEGIN) &&
           file->Read(static_cast<u8*>(buffer), size) == size;
}

bool IsName(const char16* name, const char* other)
{
    while (*other != 0 && *name == static_cast<u8>(*other)) {
        name++;
        other++;
    }
    return *name == 0 && *other == 0;
}

// the place of the file in the archive (0: not found)
u32 FindInTable(const u8* table, u32 tableSize, const char* name, u32 size)
{
    const ArchiveEntry* entries = reinterpret_cast<const ArchiveEntry*>(table);
    const u32 num = entries->size;
    if (num > tableSize / sizeof(ArchiveEntry)) {
        return 0;
    }
    const u32 names = num * sizeof(ArchiveEntry);
    const u32 nameSize = (std::strlen(name) + 1) * sizeof(char16);
    for (u32 i = 0; i < num; i++) {
        const ArchiveEntry& entry = entries[i];
        if (!entry.isFolder && entry.size == size && names + entry.name + nameSize <= tableSize &&
            IsName(reinterpret_cast<const char16*>(table + names + entry.name), name)) {
            return entry.offset;
        }
    }
    return 0;
}

// Only the one picture: the whole archive has 200 KB.
bool ReadPicture(u8* picture)
{
    ssys::ma::File file;
    ArchiveHeader header;
    if (!file.Open(sead::SafeStringBase<char>("Layout/Board/board.arc")) || !ReadAt(&file, 0, &header, sizeof(header)) ||
        header.magic != ARCHIVE_MAGIC || header.tableSize < sizeof(ArchiveEntry) || header.tableSize > TABLE_SIZE_MAX) {
        return false;
    }
    u8* table = static_cast<u8*>(GetHeap()->tryAlloc(header.tableSize, sizeof(u32)));
    if (table == NULL) {
        return false;
    }
    u32 offset = 0;
    if (ReadAt(&file, header.tableOffset, table, header.tableSize)) {
        offset = FindInTable(table, header.tableSize, "tc_write_btn.bclim", PICTURE_DATA_SIZE + sizeof(PictureInfo));
    }
    GetHeap()->free(table);
    PictureInfo info;
    return offset != 0 && ReadAt(&file, offset + PICTURE_DATA_SIZE, &info, sizeof(info)) && info.width == PICTURE_SIZE &&
           info.height == PICTURE_SIZE && info.format == PICTURE_FORMAT && ReadAt(&file, offset, picture, PICTURE_DATA_SIZE);
}

bool LoadPicture()
{
    if (s_pPicture != NULL) {
        return true;
    }
    u8* picture = static_cast<u8*>(GetHeap()->tryAlloc(PICTURE_DATA_SIZE, TEXTURE_ALIGNMENT));
    if (picture == NULL) {
        return false;
    }
    if (!ReadPicture(picture)) {
        GetHeap()->free(picture);
        return false;
    }
    nngxUpdateBuffer(picture, PICTURE_DATA_SIZE);
    s_pPicture = picture;
    return true;
}

void ShowPicture(BsMenuPassport* menu)
{
    Layout& layout = menu->m_ChangeWindow.m_Layout;
    nw::lyt::Pane* pane = layout.FindPane("P_pct_01");
    if (pane == NULL || !LoadPicture()) {
        return;
    }
    nw::lyt::TextureInfo texture;
    texture.physicalAddress = nngxGetPhysicalAddr(reinterpret_cast<uptr>(s_pPicture));
    texture.size = nw::lyt::TexSize(PICTURE_SIZE, PICTURE_SIZE);
    texture.realSize = texture.size;
    texture.format = PICTURE_FORMAT;
    nw::lyt::Material* material = pane->GetMaterial(0);
    material->GetTexMapAry()->Set(texture);
    // (the empty one is a half that is mirrored)
    nw::lyt::TexSRT* srt = material->GetTexSRTAry();
    srt->translate = nn::math::VEC2(0.0f, 0.0f);
    srt->scale = nn::math::VEC2(1.0f, 1.0f);
    material->SetCacheDirty();
    layout.Animate();
}
} // namespace

void Initialize()
{
    *LeafHook_CensusPlayer = OnCensusPlayer;
    *LeafHook_CensusHeader = OnCensusHeader;
    *LeafHook_CensusTitle = OnCensusTitle;
    *LeafHook_CensusValueShown = OnCensusValueShown;
}

void Update()
{
    BsMenuPassport* menu = BsMenuPassport::s_pInstance;
    if (menu != NULL) {
        s_ClosedFrames = 0;
        if (menu != s_pMenu && menu->m_ChangeWindow.m_CanUseCensus) {
            ShowPicture(menu);
        }
    } else if (s_pPicture != NULL && ++s_ClosedFrames > FREE_FRAMES) {
        GetHeap()->free(s_pPicture);
        s_pPicture = NULL;
    }
    s_pMenu = menu;
}
} // namespace census
