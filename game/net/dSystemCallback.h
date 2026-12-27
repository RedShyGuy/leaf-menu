#pragma once

#include "types.h"

namespace nn {
namespace pia {
// a console of a session
struct StationId
{
    u32 low;
    u32 high;
};
} // namespace pia
} // namespace nn

namespace net {
// What the network tells the game. The game calls it from the thread of the network. (The order of the functions is the one of
// the game.)
class SystemCallback
{
public:
    // (in the game: the destructor. A destructor here would need code at the end of the program.)
    virtual void Unknown0() = 0;
    virtual void Unknown4() = 0;
    // whether a player with this name may join
    virtual bool OnJoinApproval(const char16_t* name, u32 length) = 0;
    virtual void OnStationJoined(const nn::pia::StationId& station, const char16_t* name, u32 length, u32 frame) = 0;
    virtual void OnStationLeft(const nn::pia::StationId& station, u32 frame) = 0;
    // data: the receive buffer of the game (RECEIVE_BUFFER_SIZE), size: what has arrived
    virtual void OnReceive(const nn::pia::StationId& station, const void* data, u32 size) = 0;
    virtual void OnMessage(const u32* principalId, const wchar_t* text, u32 length, u32 isNotification) = 0;
    virtual void OnNotification(const u32* principalId, u32 param1, u32 param2, const wchar_t* text, u32 length,
                                bool isFromHandler) = 0;

    static const u32 RECEIVE_BUFFER_SIZE = 0xE000;
};
} // namespace net
