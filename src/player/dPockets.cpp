#include "player/dPockets.h"

#include "Sv/dSvCensus.h"
#include "Sv/dSvFgName.h"
#include "Sv/dSvFgNameId.h"
#include "Sv/dSvPlayer.h"
#include "Sv/dSvPlayerInventory.h"
#include "common/dSettings.h"
#include "fgobj/fgobj_Api.h"
#include "leaf/dHook.h"
#include "netgame/netgame_Api.h"
#include "stage/stage_Api.h"

LEAF_HOOK(PutIntoPockets, bool (*)(SvPlayerInventory* inventory, const SvFgName* item, u32 appearance, u32 isUnlocked));
LEAF_HOOK(RequestPickUp, s32 (*)(fgobj::PlaceType type, const SvFgName& replace, const SvFgName& fg1, const SvFgName& fg2,
                                 s32 x, s32 z, u8 layer, u8 treeFallDir, u8 shakeType, bool fellTree, u8 treeCutCount));

namespace pockets {
namespace {
const u32 WALLET_MAX = 99999;
const u32 FRUIT_MAX = 9;
const u32 PAPER_MAX = 4;
const u32 TURNIPS_MAX = 10; // in tens
const u32 HUNDREDS_MAX = 10; // (then it is a bag of 1,000 bells)
const u32 THOUSANDS_MAX = 99;
const u16 FLAGS_COMMON = 0xC000;
const u16 FLAG_EARNED = 1 << 0; // money that counts as earned when the player gets it

// How an item stacks: as the game does it when the player drags one item onto another in the pockets.
struct Stack
{
    u16 first; // the same for items that go together
    u32 count;
    u32 max; // 0: it does not stack
};

Stack GetStack(const SvFgName& item)
{
    const u16 id = item.id & SvFgName::ID_MASK;
    switch (item.GetKind()) {
    case item::KIND_MONEY:
        if (id < item::ID_BELLS_1000) {
            return {item::ID_BELLS_100, id - item::ID_BELLS_100 + 1u, HUNDREDS_MAX};
        }
        return {item::ID_BELLS_1000, id - item::ID_BELLS_1000 + 1u, THOUSANDS_MAX};
    case item::KIND_TURNIPS:
        return {item::ID_10_TURNIPS, id - item::ID_10_TURNIPS + 1u, TURNIPS_MAX};
    case item::KIND_FRUIT:
    case item::KIND_PERFECT_FRUIT: {
        const u16 basket = Func76B5AC(item);
        return {basket, 1, basket != SvFgName::ID_EMPTY ? FRUIT_MAX : 0};
    }
    case item::KIND_FRUIT_BASKET:
    case item::KIND_PERFECT_FRUIT_BASKET:
        return {id, item.Func76C9CC(), FRUIT_MAX};
    case item::KIND_PAPER:
        return {id, item.Func76C290(), PAPER_MAX};
    default:
        return {id, 1, 0};
    }
}

SvFgName MakeStack(const SvFgName& item, const Stack& stack, u32 count)
{
    SvFgName result = item;
    result.flags &= FLAGS_COMMON;
    result.id = stack.first;
    switch (item.GetKind()) {
    case item::KIND_FRUIT:
    case item::KIND_PERFECT_FRUIT:
    case item::KIND_FRUIT_BASKET:
    case item::KIND_PERFECT_FRUIT_BASKET:
        if (count == 1) {
            result.id = Func76A3EC(result);
        } else {
            result.SetMtFruitCount(count);
        }
        break;
    case item::KIND_PAPER:
        result.SetPaperCount(count);
        break;
    default:
        result.id = stack.first + count - 1;
        break;
    }
    return result;
}

u32 GetBells(const SvFgName& money)
{
    const Stack stack = GetStack(money);
    return stack.count * (stack.first == item::ID_BELLS_1000 ? 1000 : 100);
}

// The bells go into the wallet until it is full. As in the menu of the game, what is left is a whole bag, so a few bells can
// be missing up to the full wallet.
SvFgName PutIntoWallet(SvPlayer* player, const SvFgName& money, bool isDone)
{
    const u32 bells = GetBells(money);
    u32 wallet = player->pocketMoney.Get() + bells;
    SvFgName left(SvFgName::ID_EMPTY);
    if (wallet > WALLET_MAX) {
        const u32 over = wallet - WALLET_MAX;
        const bool isHundreds = over <= 900;
        const u32 count = isHundreds ? (over + 99) / 100 : (over + 999) / 1000;
        const u32 rest = count * (isHundreds ? 100 : 1000);
        if (rest >= bells) {
            return money;
        }
        left.id = (isHundreds ? item::ID_BELLS_100 : item::ID_BELLS_1000) + count - 1;
        wallet -= rest;
    }
    if (isDone) {
        Func2C0284(&player->inventory, wallet);
    }
    return left;
}

// The item goes to the slots that have room for it. Returns what is left of it.
// slot: where the item lies itself (-1: nowhere). isDone false: only looks how much there is room for
SvFgName Store(SvPlayer* player, const SvFgName& item, s32 slot, bool isDone)
{
    SvFgName left = item.GetKind() == item::KIND_MONEY ? PutIntoWallet(player, item, isDone) : item;
    SvPlayerInventory& inventory = player->inventory;
    for (u32 i = 0; i < SvPlayerInventory::SIZE && left.id != SvFgName::ID_EMPTY; i++) {
        const Stack from = GetStack(left);
        if (from.max == 0) {
            break;
        }
        if (static_cast<s32>(i) == slot || inventory.appearances[i] != SvPlayerInventory::APPEARANCE_NORMAL) {
            continue;
        }
        const SvFgName other = inventory.items[i];
        const Stack to = GetStack(other);
        if (to.max == 0 || to.first != from.first || to.count >= to.max) {
            continue;
        }
        const u32 sum = from.count + to.count;
        const u32 count = sum < to.max ? sum : to.max;
        left = sum > count ? MakeStack(left, from, sum - count) : SvFgName(SvFgName::ID_EMPTY);
        if (isDone) {
            const SvFgName stacked = MakeStack(other, to, count);
            Func2BFF98(&inventory, i, &stacked, SvPlayerInventory::APPEARANCE_NORMAL, 1);
        }
    }
    return left;
}

// (what a dream or a tour does with the pockets is left to the game)
bool IsStacking()
{
    return g_Settings.areItemsStacked && netgame::GetNetgameType() != netgame::TYPE_DREAM &&
           !stage::IsKind(stage::KIND_TOUR, stage::GetCurrent());
}

bool HasRoom(SvPlayer* player, const SvFgName& item)
{
    return Store(player, item, -1, false).id == SvFgName::ID_EMPTY;
}

// (also called for the other players of a visit)
bool OnPutIntoPockets(SvPlayerInventory* inventory, const SvFgName* item, u32 appearance, u32 isUnlocked)
{
    SvPlayer* player = SvGetCurrentPlayer();
    if (!IsStacking() || player == NULL || inventory != &player->inventory) {
        return Func2BFDE0(inventory, item, appearance, isUnlocked);
    }
    const s32 slot = inventory->FindEmptySlot();
    if (slot < 0) {
        if (!HasRoom(player, *item)) {
            return Func2BFDE0(inventory, item, appearance, isUnlocked);
        }
        // (the game counts it when the money comes into a slot)
        if (item->GetKind() == item::KIND_MONEY && (item->flags & FLAG_EARNED) != 0) {
            GetCensus()->AddBellsEarned(GetBells(*item));
        }
        Store(player, *item, -1, true);
        return true;
    }
    if (!Func2BFDE0(inventory, item, appearance, isUnlocked)) {
        return false;
    }
    const SvFgName added = inventory->items[slot];
    const SvFgName left = Store(player, added, slot, true);
    if (left.id != added.id || left.flags != added.flags) {
        Func2BFF98(inventory, slot, &left, SvPlayerInventory::APPEARANCE_NORMAL, 1);
    }
    return true;
}

// the game has looked for an empty slot: with full pockets there can still be room on a stack
s32 OnRequestPickUp(fgobj::PlaceType type, const SvFgName& replace, const SvFgName& fg1, const SvFgName& fg2, s32 x, s32 z,
                    u8 layer, u8 treeFallDir, u8 shakeType, bool fellTree, u8 treeCutCount)
{
    if (type == fgobj::PLACE_TYPE_PICK_UP_FULL || type == fgobj::PLACE_TYPE_DIG_ITEM_FULL) {
        SvPlayer* player = SvGetCurrentPlayer();
        if (IsStacking() && player != NULL && HasRoom(player, replace)) {
            type = type == fgobj::PLACE_TYPE_PICK_UP_FULL ? fgobj::PLACE_TYPE_PICK_UP : fgobj::PLACE_TYPE_DIG_ITEM;
        }
    }
    return fgobj::RequestPlace(type, replace, fg1, fg2, x, z, layer, treeFallDir, shakeType, fellTree, treeCutCount);
}
} // namespace

void Initialize()
{
    *LeafHook_PutIntoPockets = OnPutIntoPockets;
    *LeafHook_RequestPickUp = OnRequestPickUp;
}
} // namespace pockets
