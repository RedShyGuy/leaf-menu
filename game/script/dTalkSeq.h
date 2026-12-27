#pragma once

#include "types.h"

namespace script {
// writes the text of a talk letter by letter (only what is used is here)
class TalkSeq
{
public:
    TalkSeq() = delete;

    u8 unk_0x0[0xBC];
    f32 m_WaitOverride; // 0xBC the speed that the notes of a song give (negative: no song; every page begins so)
    u8 unk_0xC0[0xA];
    u8 m_IsInstant;     // 0xCA the text is written at once, without pauses (every page begins with 0)
};
static_assert(offsetof(TalkSeq, m_WaitOverride) == 0xBC);
static_assert(offsetof(TalkSeq, m_IsInstant) == 0xCA);
} // namespace script
