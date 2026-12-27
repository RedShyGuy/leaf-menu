#include "game/dGameSpeed.h"

#include "Other/dUlcdFramework.h"
#include "common/dSettings.h"
#include "netgame/dNetGameMgr.h"

namespace gamespeed {
namespace {
const u32 VBLANKS_NORMAL = 2; // 30 frames per second
const u32 VBLANKS_FAST = 1;   // 60

// The consoles of a connection count their frames together: a faster one would run away from the others.
bool IsConnected()
{
    const netgame::NetGameMgr* mgr = netgame::NetGameMgr::s_pInstance;
    return mgr != NULL && (mgr->m_IsInNetSession || mgr->m_IsInNetgame);
}
} // namespace

void Update()
{
    const bool isFast = g_Settings.isGameFast && !IsConnected();
    UlcdFramework::GetInstance()->waitVBlankCount = isFast ? VBLANKS_FAST : VBLANKS_NORMAL;
}
} // namespace gamespeed
