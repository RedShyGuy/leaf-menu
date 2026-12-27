#pragma once

#include "nn/Result.h"
#include "types.h"

namespace nn {
namespace pia {
namespace common {
// what has become of a call to the server
class CallContext
{
public:
    enum State : u8
    {
        STATE_NOT_CALLED = 0,
        STATE_CALL_IN_PROGRESS = 1,
        STATE_CALL_SUCCESS = 2,
    };

    CallContext();

    State m_State;            // 0x00
    nn::Result m_Result;      // 0x04
    void* m_Callback;         // 0x08
    void* m_pCallbackArg;     // 0x0C
    bool m_IsCancelRequested; // 0x10
};
ASSERT_SIZE(CallContext, 0x14);
} // namespace common
} // namespace pia
} // namespace nn
