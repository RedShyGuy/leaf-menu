#include "protection/dProtection.h"

#include <cstring>

#include "net/nex/dSystem.h"
#include "netgame/dNetGameMgr.h"
#include "protection/dCheckSettings.h"
#include "protection/dPacketCheck.h"
#include "protection/dSystemCheck.h"

namespace protection {
namespace {
using netgame::NetGameMgr;
using netgame::PlayerNo;
using nn::pia::StationId;

// Takes the place of the AvatarMgr of the game and gives everything on to it.
class Filter : public net::SystemCallback
{
public:
    void Unknown0() override {}
    void Unknown4() override {}
    bool OnJoinApproval(const char16_t* name, u32 length) override { return GetNext()->OnJoinApproval(name, length); }
    void OnStationJoined(const StationId& station, const char16_t* name, u32 length, u32 frame) override
    {
        GetNext()->OnStationJoined(station, name, length, frame);
    }
    void OnStationLeft(const StationId& station, u32 frame) override { GetNext()->OnStationLeft(station, frame); }
    void OnReceive(const StationId& station, const void* data, u32 size) override;
    void OnMessage(const u32* principalId, const wchar_t* text, u32 length, u32 isNotification) override
    {
        GetNext()->OnMessage(principalId, text, length, isNotification);
    }
    void OnNotification(const u32* principalId, u32 param1, u32 param2, const wchar_t* text, u32 length,
                        bool isFromHandler) override
    {
        GetNext()->OnNotification(principalId, param1, param2, text, length, isFromHandler);
    }

private:
    static netgame::AvatarMgr* GetNext() { return NetGameMgr::s_pInstance->GetAvatarMgr(); }
};
Filter s_Filter;

// (called by the thread of the network)
void Filter::OnReceive(const StationId& station, const void* data, u32 size)
{
    const PlayerNo sender = GetNext()->GetPlayerNo(station);
    if (data == NULL || size < sizeof(netgame::PacketHead) || sender >= netgame::PLAYER_NO_MAX) {
        GetNext()->OnReceive(station, data, size); // (the game does nothing with it)
        return;
    }
    // (the receive buffer of the game: nobody else uses it until this returns)
    u8* bytes = static_cast<u8*>(const_cast<void*>(data));
    netgame::PacketHead* head = reinterpret_cast<netgame::PacketHead*>(bytes);
    u8* body = bytes + sizeof(netgame::PacketHead);
    if (head->isSystem) {
        if (!systemcheck::Check(head->kind, body, size - sizeof(netgame::PacketHead), sender)) {
            head->kind = netgame::SYSTEM_PACKET_NONE;
        }
    } else {
        const u32 sizeMin = sizeof(netgame::PacketHead) + sizeof(netgame::BatchHeader);
        if (size < sizeMin) {
            // the game would read the rest from what arrived before
            std::memset(bytes + size, 0, sizeMin - size);
            size = sizeMin;
        }
        packetcheck::Check(body, size - sizeof(netgame::PacketHead));
    }
    GetNext()->OnReceive(station, data, size);
}

bool IsOn()
{
    return IsActionCheckOn() || IsDataCheckOn() || IsItemCheckOn() || IsBadgeCheckOn();
}
} // namespace

void Update()
{
    packetcheck::Update();
    systemcheck::Update();
    net::nex::System* system = net::nex::System::s_pInstance;
    if (system == NULL || NetGameMgr::s_pInstance == NULL) {
        return;
    }
    // (every connection has a new System. While the game moves a town to another console, it has a callback of its own.)
    net::SystemCallback* original = NetGameMgr::s_pInstance->GetAvatarMgr();
    if (IsOn() && system->m_pCallback == original) {
        system->m_pCallback = &s_Filter;
    } else if (!IsOn() && system->m_pCallback == &s_Filter) {
        system->m_pCallback = original;
    }
}
} // namespace protection
