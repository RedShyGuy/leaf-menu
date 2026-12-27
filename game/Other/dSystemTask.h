#pragma once

#include "types.h"

namespace sead {
class Heap;
} // namespace sead

// the state of the system task (names are ours)
struct SystemTaskState
{
    u8 unk_0x0;
    bool isEntered;
    void* processMgr; // 0x4
    // 0x8 "SystemHeap": what the game has left for everything without a heap of its own; with lock
    sead::Heap* systemHeap;
    sead::Heap* debugRootHeap; // 0xC
};
ASSERT_SIZE(SystemTaskState, 0x10);
extern SystemTaskState g_SystemTaskState;
