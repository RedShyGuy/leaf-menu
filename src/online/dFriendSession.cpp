#include "online/dFriendSession.h"

#include "leaf/dHook.h"
#include "net/nex/dImpl.h"
#include "nn/pia/common/common_CallContext.h"
#include "nn/pia/session/session_Session.h"

LEAF_HOOK(JoinSessionByOwner, s32 (*)(net::nex::Impl* impl, const u32& ownerPid));

namespace friendsession {
namespace {
using net::nex::Impl;
using nn::pia::common::CallContext;
using nn::pia::session::Session;

const u32 SESSION_NUM_MAX = 16;
const u8 REPORT_LEVEL = 3;

// (the same as for the other searches of the game)
nn::Result Startup(Impl* impl)
{
    Session::StartupSetting setting = {};
    setting.isHostMigrationEnabled = true;
    setting.timeoutMSec = 10000;
    setting.keepAliveIntervalMSec = 1000;
    setting.bandwidthCheckBandwidth = -1;
    setting.bandwidthCheckDurationMSec = 1000;
    return impl->StartupSession(setting);
}

// the newest session the player is in (0: none)
nn::Result FindSession(u32 principalId, u32* sessionId)
{
    Session* session = Session::s_pInstance;
    nn::pia::inet::NexMatchmakeSession* matchmake = session->m_pMatchmakeSessions[session->m_CurrentIndex];
    CallContext context;
    const nn::Result result = matchmake->GetJoinedSessionsAsync(&context, principalId);
    if (result.IsFailure()) {
        return result;
    }
    u32 ids[SESSION_NUM_MAX];
    u32 num = 0;
    while (!matchmake->IsGetJoinedSessionsCompleted(SESSION_NUM_MAX, ids, &num)) {
        net::nex::Dispatch();
    }
    if (context.m_State != CallContext::STATE_CALL_SUCCESS) {
        return context.m_Result;
    }
    // (the server counts them up)
    *sessionId = 0;
    for (u32 i = 0; i < num; i++) {
        *sessionId = ids[i] > *sessionId ? ids[i] : *sessionId;
    }
    return result;
}

s32 JoinSessionByOwner(Impl* impl, const u32& ownerPid)
{
    impl->m_OwnerPrincipalId = ownerPid;
    u32 sessionId = 0;
    nn::Result result = Startup(impl);
    if (result.IsSuccess()) {
        result = FindSession(ownerPid, &sessionId);
    }
    if (result.IsFailure()) {
        impl->ReportPiaResult(REPORT_LEVEL, result, 0, 0);
        if (Session::s_pInstance != NULL) {
            Session::s_pInstance->Cleanup();
        }
        impl->m_IsSessionStarted = false;
        impl->m_SendSkipCount = 0;
        return Impl::RESULT_FAILURE;
    }
    return sessionId != 0 ? impl->JoinSessionById(sessionId) : Impl::RESULT_FAILURE;
}
} // namespace

void Initialize()
{
    *LeafHook_JoinSessionByOwner = JoinSessionByOwner;
}
} // namespace friendsession
