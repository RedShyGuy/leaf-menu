#include "town/dShells.h"

#include "Bs/dBsGrowUp.h"
#include "Sv/dSvFgName.h"
#include "Sv/dSvGardenPlus.h"
#include "common/dFieldSize.h"
#include "fgobj/fgobj_Api.h"
#include "field/dField.h"
#include "field/dFieldAttribute.h"
#include "stage/stage_Api.h"

namespace shells {
namespace {
struct Shell
{
    u8 x;
    u8 z;
    SvFgNameData item;
};
const u32 SHELL_MAX = 128;

// a field with beaches (both are always in memory, and the game looks at both wherever the player is)
struct Beach
{
    FieldName field;
    stage::Name stage;
    Shell shells[SHELL_MAX];
    u32 shellNum;
    s32 row; // the shells are searched row by row, one in a frame
};
Beach s_Beaches[] = {{FIELD_NAME_TOWN, stage::NAME_VILLAGE, {}, 0, 0},
                     {FIELD_NAME_LOBBY_ISLAND, stage::NAME_LOBBY_ISLAND, {}, 0, 0}};

s8 s_Minute;
bool s_IsDue;

// whether the game has just gone through the shells
bool IsUpdated()
{
    const BsGrowUp* growUp = BsGrowUp::s_pInstance;
    const s8 minute = BsGrowUp::s_LastMinute;
    const bool isDue = growUp != NULL && growUp->m_IsFieldUpdate;
    const bool isMinute = minute != s_Minute && minute % BsGrowUp::SHELL_INTERVAL == BsGrowUp::SHELL_MINUTE;
    const bool isUpdated = !isDue && (s_IsDue || isMinute);
    s_Minute = minute;
    s_IsDue = isDue;
    return isUpdated;
}

void PutBack(const Shell& shell, stage::Name stage)
{
    SvFgName item(shell.item.id);
    item.flags = shell.item.flags;
    ReplaceFieldItem(shell.x, shell.z, 0, stage, item);
    if (stage == stage::GetCurrent()) {
        fgobj::RefreshUnit(shell.x, shell.z, true);
    }
}

void CheckShells(Beach* beach, const Field* field, bool isUpdated)
{
    u32 index = 0;
    while (index < beach->shellNum) {
        const Shell& shell = beach->shells[index];
        const SvFgName* now = field->GetFg(shell.x, shell.z, 0);
        if (now != NULL && now->id == shell.item.id) {
            index++;
        } else if (isUpdated && now != NULL && now->id == SvFgName::ID_EMPTY) {
            PutBack(shell, beach->stage);
            index++;
        } else {
            // (picked up, or another town)
            beach->shells[index] = beach->shells[--beach->shellNum];
        }
    }
}

bool IsKnown(const Beach& beach, s32 x, s32 z)
{
    for (u32 i = 0; i < beach.shellNum; i++) {
        if (beach.shells[i].x == x && beach.shells[i].z == z) {
            return true;
        }
    }
    return false;
}

void SearchRow(Beach* beach, const Field* field)
{
    const s32 z = beach->row;
    for (s32 x = 0; x < fieldsize::SIZE_X && beach->shellNum < SHELL_MAX; x++) {
        const SvFgName* item = field->GetFg(x, z, 0);
        if (item != NULL && item->id > SvFgName::ID_FIELD_OBJECT_MAX && item->id != SvFgName::ID_EMPTY &&
            item->GetKind() == item::KIND_SHELL && !HasAttributeFlag02At(x, z, beach->field) && !IsKnown(*beach, x, z)) {
            beach->shells[beach->shellNum++] = {static_cast<u8>(x), static_cast<u8>(z), {item->id, item->flags}};
        }
    }
    beach->row = (z + 1) % fieldsize::SIZE_Z;
}
} // namespace

void Update()
{
    const bool isUpdated = IsUpdated();
    for (Beach& beach : s_Beaches) {
        const Field* field = stage::GetField(beach.field);
        if (field == NULL || GetGardenPlus() == NULL) {
            beach.shellNum = 0;
            continue;
        }
        CheckShells(&beach, field, isUpdated);
        SearchRow(&beach, field);
    }
}
} // namespace shells
