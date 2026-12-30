#pragma once

#include "types.h"

// The settings that are saved on the SD card. 0 is always as in the original game; new ones go to the end.
struct Settings
{
    u8 isGameFast;
    u8 isTextFast;
    u8 isWalkingOver;
    // The protections (src/protection) are on from the start, so 0 is on here.
    u8 isActionCheckOff;
    u8 isDataCheckOff;
    u8 isItemCheckOff;
    u8 isBadgeCheckOff;
    u8 isGrassKept;
    u8 areItemsKept;
    u8 arePlantsKept;
    u8 isPlacedAnywhere;
    u8 isTreeSizeKept;
    u8 isBushSizeKept;
    u8 areFlowersKept;
    u8 areShopsOpen;
    u8 isMovingOutStopped;
    u8 isMovingInStopped;
    u8 areItemsStacked;
    u8 isCensusShown;
};

extern Settings g_Settings;
