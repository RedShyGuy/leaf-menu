#pragma once

namespace sead {
class ExpHeap;
} // namespace sead

// the heaps of the game (only what is used)
namespace HeapInit {
// for short work, e.g. of the day change (0x19000 bytes; without lock)
extern sead::ExpHeap* s_pWorkHeap;
} // namespace HeapInit
