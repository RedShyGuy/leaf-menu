#include "items/dItemPlace.h"

#include "Player/dPlayerApi.h"
#include "Sv/dSvFgName.h"
#include "Sv/dSvFgNameId.h"
#include "fgobj/fgobj_Api.h"
#include "items/dItemGround.h"
#include "items/dItemObject.h"
#include "stage/stage_Api.h"

namespace itemplace {
namespace {
using itemground::HANDLE_NONE;
// the request that is on its way (to the host, in multiplayer)
s32 s_Handle = HANDLE_NONE;
} // namespace

leaf::Message Place(u16 number)
{
    if (PlayerGetActor(netgame::PLAYER_NO_MY_NO, false) == NULL || !stage::IsKind(stage::KIND_OUTDOOR, stage::GetCurrent())) {
        return leaf::Warning("Items_Outdoor_Text");
    }
    if (s_Handle != HANDLE_NONE) {
        // (a very fast press: the place of the item before is not taken yet)
        return NULL;
    }
    const SvFgName item = itemobject::MakeItem(number);
    if (item.id == SvFgName::ID_EMPTY) {
        return leaf::Warning("Items_NoSpace_Text");
    }
    if (item.id > SvFgName::ID_FIELD_OBJECT_MAX) {
        s_Handle = fgobj::RequestThrow(&item);
    } else {
        s32 x;
        s32 z;
        // (where the player stands only what can be walked through)
        const bool isBeside = item.id != item::ID_PATTERN && !itemobject::IsPassable(item.id);
        if (!itemground::FindUnit(&x, &z, itemground::GetCheck(item), false, isBeside)) {
            return leaf::Warning("Items_NoSpace_Text");
        }
        s_Handle = itemground::RequestPlace(item, x, z);
    }
    return s_Handle != HANDLE_NONE ? leaf::Message(NULL) : leaf::Warning("Items_NoSpace_Text");
}

void Update()
{
    if (s_Handle != HANDLE_NONE && fgobj::GetPlaceRequestState(s_Handle) != fgobj::PLACE_REQUEST_STATE_IN_PROGRESS) {
        s_Handle = HANDLE_NONE;
    }
}
} // namespace itemplace
