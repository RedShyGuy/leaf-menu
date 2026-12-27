#pragma once

#include "common/dSettings.h"

// Which protections are on. (Their settings are 0 while they are on, so that they are on from the start.)
namespace protection {
inline bool IsActionCheckOn()
{
    return g_Settings.isActionCheckOff == 0;
}

inline bool IsDataCheckOn()
{
    return g_Settings.isDataCheckOff == 0;
}

inline bool IsItemCheckOn()
{
    return g_Settings.isItemCheckOff == 0;
}

inline bool IsBadgeCheckOn()
{
    return g_Settings.isBadgeCheckOff == 0;
}
} // namespace protection
