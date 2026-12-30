#pragma once

#include "types.h"
#include "Other/dLayout.h"

// the tabs of the TPC (only what is used is here)
class ChangeMenuWindow
{
public:
    ChangeMenuWindow() = delete;

    u8 unk_0x0[4];           // 0x000
    ::Layout m_Layout;       // 0x004
    u8 unk_0x150[0x660];     // 0x150
    bool m_CanUseCensus;     // 0x7B0 the census tab is shown
};
ASSERT_SIZE(ChangeMenuWindow, 0x7B4);

// the menu of the TPC with the initiatives, the census and the passport
class BsMenuPassport
{
public:
    enum Window
    {
        WINDOW_LIFE_SUPPORT = 0,
        WINDOW_CENSUS = 1,
        WINDOW_PASSPORT = 2,
    };

    BsMenuPassport() = delete;

    static BsMenuPassport* s_pInstance; // NULL: closed

    u8 unk_0x0[0x4C];                // 0x00
    ChangeMenuWindow m_ChangeWindow; // 0x4C
};
