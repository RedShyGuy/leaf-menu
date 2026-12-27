#pragma once

#include "types.h"

#pragma pack(push, 1)
// a design ("My Design"): four parts of 32x32 pixels, only the clothes use the last three
struct SvMyDesign
{
    static const u32 TITLE_LENGTH = 0x15;
    static const u32 SIZE = 32;
    static const u32 COLOR_TRANSPARENT = 15;

    // the color of a pixel: RGBA4, but the last four bits are not the alpha
    u16 GetPixelValue(u32 color) const;

    /* 0x0000 */ char16 title[TITLE_LENGTH];
    /* 0x002A */ u8 unk_0x2A[0x42];
    /* 0x006C */ u32 pattern[4][SIZE][SIZE / 8]; // the numbers of the colors, four bits each from the lowest on
    /* 0x086C */ u8 unk_0x86C[4];
};
ASSERT_SIZE(SvMyDesign, 0x870);

// the designs of a player
struct SvPlayerDesigns
{
    static const u32 NUM = 10;

    /* 0x0000 */ SvMyDesign designs[NUM];
    /* 0x5460 */ u8 order[NUM]; // the numbers of the designs as the menu of the game shows them
    /* 0x546A */ u16 pad_0x546A;
};
ASSERT_SIZE(SvPlayerDesigns, 0x546C);
#pragma pack(pop)

// a design by its ID: bits 0..3 the number, 4..7 the owner, 8..11 the kind. The game does not test the owner, so the result can
// be a small number instead of an address.
SvMyDesign* GetDesign(u16 id);

enum DesignKind
{
    DESIGN_KIND_STAND = 6,
};
const u32 DESIGN_STAND_NUM = 8;
