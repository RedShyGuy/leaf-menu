#pragma once

#include "Sv/dSvFgName.h"
#include "Sv/dSvMyDesign.h"
#include "items/dModelPicture.h"
#include "nn/math/math_Vector3.h"
#include "types.h"

// What the game does not know about the objects of the field, because nobody can carry them: their names and pictures.
namespace itemobject {
struct FieldObject
{
    u16 number;
    s16 drawing;        // the number of its model (GetModel)
    const char* label;  // (NULL: it has the name of nameItem)
    const char* ending; // the text after it (NULL: none)
    u16 nameItem;
    u16 small; // the item whose picture is in the corner (0: none)
};

// what hangs on a grown tree
struct TreeFruit
{
    u16 item;
    nn::math::VEC3 offset; // from where the tree stands
    bool isMirrored;
};
const s32 TREE_FRUIT_NUM = 3;

// A number is an ID (item::Id), or that of a tree and one of these for a tree that only its flags tell apart (a young tree can
// only be perfect: it keeps the flag while it grows)
const u16 NUMBER_ONE_PERFECT_FRUIT = 0x1000;
const u16 NUMBER_PERFECT = 0x1100;
// a design of the player: this and its place in the menu of the game
const u16 NUMBER_DESIGN = 0x1200;
const s32 DESIGN_NUM = 10;
// (the young trees are the IDs before the tree)
const u16 TREE_STAGE_NUM = 4;

const s32 DRAWING_NUM = 52;
// (raise it when a picture changes: leaf::Catalog::Drawings)
const u32 DRAWING_VERSION = 2;

// (an empty item: the design cannot lie on the ground now)
SvFgName MakeItem(u16 number);
// the number of what is in the field (leaf::CATALOG_GAP: nothing that can be put somewhere else)
u16 GetNumber(const SvFgName& item);
// flowers, clovers and weeds: the player can stand in them
bool IsPassable(u16 id);
inline bool IsDesign(u16 number)
{
    return number >= NUMBER_DESIGN && number < NUMBER_DESIGN + DESIGN_NUM;
}
// false: not such an object, or a flower that can be picked and has both as an item
bool Find(FieldObject* object, u16 number);
// the design of a number (NULL: there is no player)
const SvMyDesign* GetDesign(u16 number);
const modelpicture::Model& GetModel(s32 drawing);
// index: up to TREE_FRUIT_NUM (false: there is none)
bool GetTreeFruit(TreeFruit* fruit, const SvFgName& tree, s32 index);
} // namespace itemobject
