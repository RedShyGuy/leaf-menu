#pragma once

#include "types.h"

namespace script {
class TalkSeq;

struct TalkSystem
{
    TalkSystem() = delete; // (only what is used is here)

    u8 unk_0x0[0x348];
    TalkSeq* m_pSeq; // 0x348
};
static_assert(offsetof(TalkSystem, m_pSeq) == 0x348);

class Mgr
{
public:
    Mgr() = delete; // (only what is used is here)

    static Mgr* s_pInstance;

    u8 unk_0x0[0x14];
    TalkSystem* m_pTalk; // 0x14
};
static_assert(offsetof(Mgr, m_pTalk) == 0x14);
} // namespace script
