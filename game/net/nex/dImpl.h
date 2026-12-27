#pragma once

#include "nn/Result.h"
#include "nn/pia/session/session_Session.h"
#include "types.h"

namespace net {
namespace nex {
// the connection to the server (only what is used is here)
class Impl
{
public:
    static const s32 RESULT_FAILURE = static_cast<s32>(0x80000006);

    Impl() = delete;

    // The player goes to the session of a friend. 0 or more: it worked. It waits until the server has answered.
    s32 JoinSessionByOwner(const u32& ownerPid);
    s32 JoinSessionById(u32 sessionId);
    // (does nothing if it is started already; fills in the rest of the setting)
    nn::Result StartupSession(nn::pia::session::Session::StartupSetting& setting);
    // level 3: the game shows the error to the player
    void ReportPiaResult(u8 level, const nn::Result& result, u32 unused0, u32 unused1);

    u8 unk_0x0[0x1C];
    u32 m_SessionId;         // 0x1C
    u32 m_OwnerPrincipalId;  // 0x20
    u8 unk_0x24[0x44];
    u8 m_SendSkipCount;      // 0x68
    bool m_IsSessionStarted; // 0x69
};
static_assert(offsetof(Impl, m_IsSessionStarted) == 0x69);

// lets the connection work for a moment
void Dispatch();
} // namespace nex
} // namespace net
