#include "game/dFastText.h"

#include "script/dMgr.h"
#include "script/dTalkSeq.h"

namespace fasttext {
void Update()
{
    const script::Mgr* mgr = script::Mgr::s_pInstance;
    if (mgr == NULL || mgr->m_pTalk == NULL || mgr->m_pTalk->m_pSeq == NULL) {
        return;
    }
    // (the game has this for some messages; every page begins without it. The text of a song stays with its notes.)
    script::TalkSeq* seq = mgr->m_pTalk->m_pSeq;
    seq->m_IsInstant = seq->m_WaitOverride < 0.0f;
}
} // namespace fasttext
