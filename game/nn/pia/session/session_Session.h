#pragma once

#include "nn/pia/inet/inet_NexMatchmakeSession.h"
#include "types.h"

namespace nn {
namespace pia {
namespace session {
// the session of this console (only what is used is here)
class Session
{
public:
    struct StartupSetting
    {
        bool isHostMigrationEnabled;       // 0x00
        const u8* identificationData;      // 0x04
        s32 cryptoMode;                    // 0x08
        u32 timeoutMSec;                   // 0x0C
        u32 keepAliveIntervalMSec;         // 0x10
        s32 bandwidthCheckBandwidth;       // 0x14
        u32 bandwidthCheckPacketSize;      // 0x18
        s32 bandwidthCheckDurationMSec;    // 0x1C
        bool isBandwidthCheckOneWay;       // 0x20
        const void* playerName;            // 0x24
    };

    Session() = delete;

    void Cleanup();

    static Session* s_pInstance;

    u8 unk_0x0[0xB5];
    u8 m_CurrentIndex;                                  // 0xB5
    u8 unk_0xB6[2];
    inet::NexMatchmakeSession* m_pMatchmakeSessions[2]; // 0xB8 (in a connection to the server)
};
ASSERT_SIZE(Session::StartupSetting, 0x28);
static_assert(offsetof(Session, m_pMatchmakeSessions) == 0xB8);
} // namespace session
} // namespace pia
} // namespace nn
