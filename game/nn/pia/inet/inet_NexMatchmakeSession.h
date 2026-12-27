#pragma once

#include "nn/Result.h"
#include "nn/pia/common/common_CallContext.h"
#include "types.h"

namespace nn {
namespace pia {
namespace inet {
// what a console asks the server about sessions (only what is used is here)
class NexMatchmakeSession
{
public:
    NexMatchmakeSession() = delete;

    // The sessions a player is in now. Only one call of an object can run at a time.
    nn::Result GetJoinedSessionsAsync(common::CallContext* context, u32 principalId);
    // true: the call is over, sessionIds and num are set if it was a success (the state of its context)
    bool IsGetJoinedSessionsCompleted(u32 numMax, u32* sessionIds, u32* num);
};
} // namespace inet
} // namespace pia
} // namespace nn
