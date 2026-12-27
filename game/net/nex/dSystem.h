#pragma once

#include "types.h"
#include "net/dSystemCallback.h"

namespace net {
namespace nex {
// a connection (only what is used is here)
class System
{
public:
    System() = delete;

    static System* s_pInstance; // NULL without a connection

    u8 unk_0x0[0x2D8];
    SystemCallback* m_pCallback;
};
static_assert(offsetof(System, m_pCallback) == 0x2D8);
} // namespace nex
} // namespace net
