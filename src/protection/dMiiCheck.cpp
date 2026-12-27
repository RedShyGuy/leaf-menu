#include "protection/dMiiCheck.h"

#include <cstring>

#include "cfl/cfl_Api.h"

namespace miicheck {
void Clean(SvPlayerMii* mii)
{
    // (the game tests an encrypted one itself when it opens it)
    if (mii->hasMii != SvPlayerMii::MII_OPEN) {
        return;
    }
    // (what has arrived is not aligned)
    CFLStoreData face;
    std::memcpy(&face, mii->data, sizeof(face));
    if (!CFLi_IsValidStoreDataInner(&face)) {
        mii->hasMii = SvPlayerMii::MII_NONE;
    }
}
} // namespace miicheck
