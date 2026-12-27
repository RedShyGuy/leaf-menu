#pragma once

#include "types.h"
#include "netgame/dAvatarMgr.h"
#include "netgame/dPacketQueue.h"

namespace netgame {
// the connection to other players (only what is used is here)
class NetGameMgr
{
public:
    NetGameMgr() = delete;

    AvatarMgr* GetAvatarMgr() { return reinterpret_cast<AvatarMgr*>(avatarMgr); }

    static NetGameMgr* s_pInstance;

    u8 unk_0x0[0x10];
    PacketQueue m_PacketQueue; // 0x10
    u8 unk_0x20[0x90];
    u8 avatarMgr[0x131B8]; // 0xB0 GetAvatarMgr (with what follows it)
    u32 m_MyPlayerNo;      // 0x13268 PlayerNo
    u8 unk_0x1326C[0x40];
    bool m_IsInNetSession; // 0x132AC from the begin of a connection on
    bool m_IsInNetgame;    // 0x132AD others are here, or the player is in another town
};
static_assert(offsetof(NetGameMgr, m_PacketQueue) == 0x10);
static_assert(offsetof(NetGameMgr, avatarMgr) == 0xB0);
static_assert(offsetof(NetGameMgr, m_MyPlayerNo) == 0x13268);
static_assert(offsetof(NetGameMgr, m_IsInNetSession) == 0x132AC);
static_assert(offsetof(NetGameMgr, m_IsInNetgame) == 0x132AD);
} // namespace netgame
