#include "items/dItemObject.h"

#include "Player/dPlayerApi.h"
#include "Sv/dSvFgNameId.h"
#include "Sv/dSvPlayer.h"
#include "leaf/dCatalog.h"
#include "protection/dItemCheck.h"

namespace itemobject {
namespace {
enum Drawing
{
    DRAWING_TREE_1,
    DRAWING_TREE_2,
    DRAWING_TREE_3,
    DRAWING_TREE_4,
    DRAWING_TREE_5,
    DRAWING_CEDAR_1,
    DRAWING_CEDAR_2,
    DRAWING_CEDAR_3,
    DRAWING_CEDAR_4,
    DRAWING_CEDAR_5,
    DRAWING_BAMBOO_1,
    DRAWING_BAMBOO_2,
    DRAWING_BAMBOO_3,
    DRAWING_BAMBOO_4,
    DRAWING_DEAD_TREE,
    DRAWING_PALM_1,
    DRAWING_PALM_2,
    DRAWING_PALM_3,
    DRAWING_PALM_4,
    DRAWING_PALM_5,
    DRAWING_HOLLY,
    DRAWING_PINK_AZALEA,
    DRAWING_WHITE_AZALEA,
    DRAWING_BLUE_HYDRANGEA,
    DRAWING_PINK_HYDRANGEA,
    DRAWING_RED_HIBISCUS,
    DRAWING_YELLOW_HIBISCUS,
    DRAWING_SWEET_OLIVE,
    DRAWING_YOUNG_BUSH,
    DRAWING_ROCK_A,
    DRAWING_ROCK_B,
    DRAWING_ROCK_C,
    DRAWING_ROCK_D,
    DRAWING_ROCK_E,
    DRAWING_WEED_A,
    DRAWING_WEED_B,
    DRAWING_WEED_C,
    DRAWING_WEED_D,
    DRAWING_CLOVERS,
    DRAWING_STUMP_HEART,
    DRAWING_STUMP_BUTTERFLY,
    DRAWING_STUMP_CITRUS,
    DRAWING_STUMP_LEAF_REDD,
    DRAWING_STUMP_CROSS,
    DRAWING_STUMP_TRIFORCE,
    DRAWING_STUMP_STAR,
    DRAWING_STUMP_CAT,
    DRAWING_STUMP_FLOWER,
    DRAWING_STUMP_LEAF,
    DRAWING_STUMP_NOTE,
    DRAWING_STUMP_CLOVER,
    DRAWING_RAFFLESIA,
    DRAWING_END,
};
static_assert(DRAWING_NUM == DRAWING_END && DRAWING_NUM <= leaf::Catalog::DRAWING_MAX, "a wrong number of drawings");

constexpr modelpicture::View FRONT = modelpicture::MakeView(20.0f);
constexpr modelpicture::View TURNED = modelpicture::MakeView(20.0f, 30.0f);
constexpr modelpicture::View STONE = modelpicture::MakeView(20.0f, -25.0f);
constexpr modelpicture::View STUMP = modelpicture::MakeView(52.0f); // (its pattern can be seen)
constexpr modelpicture::View ABOVE = modelpicture::MakeView(60.0f);

// (the bushes are from the seasons in which they bloom, the young trees are smaller)
constexpr modelpicture::Model MODELS[DRAWING_NUM] = {
    {"fg_treeA_0", "treeA", 8, FRONT, 0.62f}, // DRAWING_TREE_1
    {"fg_treeA_1", "treeA", 8, FRONT, 0.7f}, // DRAWING_TREE_2
    {"fg_treeA_2", "treeA", 8, FRONT, 0.8f}, // DRAWING_TREE_3
    {"fg_treeA_3", "treeA", 8, FRONT, 0.9f}, // DRAWING_TREE_4
    {"fg_treeA_4", "treeA", 8, FRONT, 1.0f}, // DRAWING_TREE_5
    {"fg_treeB_0", "treeB", 8, FRONT, 0.62f}, // DRAWING_CEDAR_1
    {"fg_treeB_1", "treeB", 8, FRONT, 0.7f}, // DRAWING_CEDAR_2
    {"fg_treeB_2", "treeB", 8, FRONT, 0.8f}, // DRAWING_CEDAR_3
    {"fg_treeB_3", "treeB", 8, FRONT, 0.9f}, // DRAWING_CEDAR_4
    {"fg_treeB_4", "treeB", 8, FRONT, 1.0f}, // DRAWING_CEDAR_5
    {"fg_treeD_1", "treeD", 8, FRONT, 0.7f}, // DRAWING_BAMBOO_1
    {"fg_treeD_2", "treeD", 8, FRONT, 0.8f}, // DRAWING_BAMBOO_2
    {"fg_treeD_3", "treeD", 8, FRONT, 0.9f}, // DRAWING_BAMBOO_3
    {"fg_treeD_4", "treeD", 8, FRONT, 1.0f}, // DRAWING_BAMBOO_4
    {"fg_treeA_n", "treeA", 8, FRONT, 1.0f}, // DRAWING_DEAD_TREE
    {"fg_treeC_0", "treeC", 8, TURNED, 0.62f}, // DRAWING_PALM_1
    {"fg_treeC_1", "treeC", 8, TURNED, 0.7f}, // DRAWING_PALM_2
    {"fg_treeC_2", "treeC", 8, TURNED, 0.8f}, // DRAWING_PALM_3
    {"fg_treeC_3", "treeC", 8, TURNED, 0.9f}, // DRAWING_PALM_4
    {"fg_treeC_4", "treeC", 8, TURNED, 1.0f}, // DRAWING_PALM_5
    {"fg_bushA_2", "fg_bush", 3, FRONT, 1.0f}, // DRAWING_HOLLY
    {"fg_bushB_2_pi", "fg_bush", 7, FRONT, 1.0f}, // DRAWING_PINK_AZALEA
    {"fg_bushB_2_wt", "fg_bush", 7, FRONT, 1.0f}, // DRAWING_WHITE_AZALEA
    {"fg_bushC_2_bl", "fg_bush", 9, FRONT, 1.0f}, // DRAWING_BLUE_HYDRANGEA
    {"fg_bushC_2_pi", "fg_bush", 9, FRONT, 1.0f}, // DRAWING_PINK_HYDRANGEA
    {"fg_bushD_2_re", "fg_bush", 12, FRONT, 1.0f}, // DRAWING_RED_HIBISCUS
    {"fg_bushD_2_ye", "fg_bush", 12, FRONT, 1.0f}, // DRAWING_YELLOW_HIBISCUS
    {"fg_bushE_2", "fg_bush", 17, FRONT, 1.0f}, // DRAWING_SWEET_OLIVE
    {"fg_bush_0", "fg_bush", 8, FRONT, 0.7f}, // DRAWING_YOUNG_BUSH
    {"fg_stoneA", "t_wild", 8, STONE, 1.0f}, // DRAWING_ROCK_A
    {"fg_stoneB", "t_wild", 8, STONE, 1.0f}, // DRAWING_ROCK_B
    {"fg_stoneC", "t_wild", 8, STONE, 1.0f}, // DRAWING_ROCK_C
    {"fg_stoneD", "t_wild", 8, STONE, 1.0f}, // DRAWING_ROCK_D
    {"fg_stoneE", "t_wild", 8, STONE, 1.0f}, // DRAWING_ROCK_E
    {"fg_grassA", "fg_bush", 8, FRONT, 0.8f}, // DRAWING_WEED_A
    {"fg_grassB", "fg_bush", 8, FRONT, 0.8f}, // DRAWING_WEED_B
    {"fg_grassC", "fg_bush", 8, FRONT, 0.8f}, // DRAWING_WEED_C
    {"fg_grassD", "fg_bush", 8, FRONT, 0.8f}, // DRAWING_WEED_D
    {"fg_grassE", "fg_bush", 8, ABOVE, 1.0f}, // DRAWING_CLOVERS
    {"fg_treeA_r_1", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_HEART
    {"fg_treeA_r_2", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_BUTTERFLY
    {"fg_treeA_r_3", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_CITRUS
    {"fg_treeA_r_4", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_LEAF_REDD
    {"fg_treeA_r_5", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_CROSS
    {"fg_treeA_r_6", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_TRIFORCE
    {"fg_treeB_r_1", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_STAR
    {"fg_treeB_r_2", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_CAT
    {"fg_treeB_r_3", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_FLOWER
    {"fg_treeB_r_4", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_LEAF
    {"fg_treeB_r_5", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_NOTE
    {"fg_treeB_r_6", "tree_r", 8, STUMP, 1.0f}, // DRAWING_STUMP_CLOVER
    {"fg_rafflesia", "t_wild", 8, ABOVE, 1.0f}, // DRAWING_RAFFLESIA
};

constexpr FieldObject FIELD_OBJECTS[] = {
    {item::ID_DEAD_PERFECT_TREE, DRAWING_DEAD_TREE, "DeadTree"},
    {item::ID_TREE_STUMP_HEART, DRAWING_STUMP_HEART, "Stump_Heart"},
    {item::ID_TREE_STUMP_BUTTERFLY, DRAWING_STUMP_BUTTERFLY, "Stump_Butterfly"},
    {item::ID_TREE_STUMP_CITRUS, DRAWING_STUMP_CITRUS, "Stump_Citrus"},
    {item::ID_TREE_STUMP_REDDS_LEAF, DRAWING_STUMP_LEAF_REDD, "Stump_LeafRedd"},
    {item::ID_TREE_STUMP_CROSS, DRAWING_STUMP_CROSS, "Stump_Cross"},
    {item::ID_TREE_STUMP_TRIFORCE, DRAWING_STUMP_TRIFORCE, "Stump_Triforce"},
    {item::ID_CEDAR_STUMP_STAR, DRAWING_STUMP_STAR, "Stump_Star"},
    {item::ID_CEDAR_STUMP_CAT, DRAWING_STUMP_CAT, "Stump_Cat"},
    {item::ID_CEDAR_STUMP_FLOWER, DRAWING_STUMP_FLOWER, "Stump_Flower"},
    {item::ID_CEDAR_STUMP_LEAF, DRAWING_STUMP_LEAF, "Stump_Leaf"},
    {item::ID_CEDAR_STUMP_MUSICAL_NOTE, DRAWING_STUMP_NOTE, "Stump_Note"},
    {item::ID_CEDAR_STUMP_CLOVER, DRAWING_STUMP_CLOVER, "Stump_Clover"},
    {item::ID_TREE_GROWING_1, DRAWING_TREE_1, "Tree", "Stage_1"},
    {item::ID_TREE_GROWING_2, DRAWING_TREE_2, "Tree", "Stage_2"},
    {item::ID_TREE_GROWING_3, DRAWING_TREE_3, "Tree", "Stage_3"},
    {item::ID_TREE_GROWING_4, DRAWING_TREE_4, "Tree", "Stage_4"},
    {item::ID_TREE, DRAWING_TREE_5, "Tree"},
    {item::ID_CEDAR_GROWING_1, DRAWING_CEDAR_1, "Cedar", "Stage_1"},
    {item::ID_CEDAR_GROWING_2, DRAWING_CEDAR_2, "Cedar", "Stage_2"},
    {item::ID_CEDAR_GROWING_3, DRAWING_CEDAR_3, "Cedar", "Stage_3"},
    {item::ID_CEDAR_GROWING_4, DRAWING_CEDAR_4, "Cedar", "Stage_4"},
    {item::ID_CEDAR, DRAWING_CEDAR_5, "Cedar"},
    {item::ID_BAMBOO_GROWING_1, DRAWING_BAMBOO_1, "Bamboo", "Stage_1"},
    {item::ID_BAMBOO_GROWING_2, DRAWING_BAMBOO_2, "Bamboo", "Stage_2"},
    {item::ID_BAMBOO_GROWING_3, DRAWING_BAMBOO_3, "Bamboo", "Stage_3"},
    {item::ID_BAMBOO, DRAWING_BAMBOO_4, "Bamboo"},
    {item::ID_WEED_A, DRAWING_WEED_A, "Weed_1"},
    {item::ID_WEED_B, DRAWING_WEED_B, "Weed_2"},
    {item::ID_WEED_C, DRAWING_WEED_C, "Weed_3"},
    {item::ID_WEED_D, DRAWING_WEED_D, "Weed_4"},
    {item::ID_HOLLY_BUSH_GROWING_1, DRAWING_YOUNG_BUSH, NULL, NULL, item::ID_HOLLY_SHOOT},
    {item::ID_HOLLY_BUSH, DRAWING_HOLLY, "Holly"},
    {item::ID_PINK_AZALEA_BUSH_GROWING_1, DRAWING_YOUNG_BUSH, NULL, NULL, item::ID_PINK_AZALEA_SHOOT},
    {item::ID_PINK_AZALEA_BUSH, DRAWING_PINK_AZALEA, "PinkAzalea"},
    {item::ID_WHITE_AZALEA_BUSH_GROWING_1, DRAWING_YOUNG_BUSH, NULL, NULL, item::ID_WHITE_AZALEA_SHOOT},
    {item::ID_WHITE_AZALEA_BUSH, DRAWING_WHITE_AZALEA, "WhiteAzalea"},
    {item::ID_BLUE_HYDRANGEA_BUSH_GROWING_1, DRAWING_YOUNG_BUSH, NULL, NULL, item::ID_BLUE_HYDRANGEA_SHOOT},
    {item::ID_BLUE_HYDRANGEA_BUSH, DRAWING_BLUE_HYDRANGEA, "BlueHydrangea"},
    {item::ID_PINK_HYDRANGEA_BUSH_GROWING_1, DRAWING_YOUNG_BUSH, NULL, NULL, item::ID_PINK_HYDRANGEA_SHOOT},
    {item::ID_PINK_HYDRANGEA_BUSH, DRAWING_PINK_HYDRANGEA, "PinkHydrangea"},
    {item::ID_RED_HIBISCUS_BUSH_GROWING_1, DRAWING_YOUNG_BUSH, NULL, NULL, item::ID_RED_HIBISCUS_SHOOT},
    {item::ID_RED_HIBISCUS_BUSH, DRAWING_RED_HIBISCUS, "RedHibiscus"},
    {item::ID_YELLOW_HIBISCUS_BUSH_GROWING_1, DRAWING_YOUNG_BUSH, NULL, NULL, item::ID_Y_HIBISCUS_SHOOT},
    {item::ID_YELLOW_HIBISCUS_BUSH, DRAWING_YELLOW_HIBISCUS, "YellowHibiscus"},
    {item::ID_SWEET_OLIVE_BUSH_GROWING_1, DRAWING_YOUNG_BUSH, NULL, NULL, item::ID_SWEET_OLIVE_SHOOT},
    {item::ID_SWEET_OLIVE_BUSH, DRAWING_SWEET_OLIVE, "SweetOlive"},
    {item::ID_ROCK_A, DRAWING_ROCK_A, "Rock_1"},
    {item::ID_ROCK_B, DRAWING_ROCK_B, "Rock_2"},
    {item::ID_ROCK_C, DRAWING_ROCK_C, "Rock_3"},
    {item::ID_ROCK_D, DRAWING_ROCK_D, "Rock_4"},
    {item::ID_ROCK_E, DRAWING_ROCK_E, "Rock_5"},
    {item::ID_CLOVERS_WEED, DRAWING_CLOVERS, "Clovers"},
    {item::ID_RAFFLESIA, DRAWING_RAFFLESIA, "Rafflesia"},
};

struct FruitTree
{
    u16 stage; // the first of its four stages, the tree is the next ID after them
    const char* label;
    u16 fruit;
    // (0: it has no perfect fruit)
    u16 perfectFruit;
    u16 perfectFruits;
};

constexpr FruitTree FRUIT_TREES[] = {
    {item::ID_APPLE_TREE_GROWING_1, "AppleTree", item::ID_APPLE, item::ID_PERFECT_APPLE, item::ID_PERFECT_APPLES},
    {item::ID_ORANGE_TREE_GROWING_1, "OrangeTree", item::ID_ORANGE, item::ID_PERFECT_ORANGE, item::ID_PERFECT_ORANGES},
    {item::ID_PEAR_TREE_GROWING_1, "PearTree", item::ID_PEAR, item::ID_PERFECT_PEAR, item::ID_PERFECT_PEARS},
    {item::ID_PEACHES_TREE_GROWING_1, "PeachesTree", item::ID_PEACH, item::ID_PERFECT_PEACH, item::ID_PERFECT_PEACHES},
    {item::ID_CHERRY_TREE_GROWING_1, "CherryTree", item::ID_CHERRY, item::ID_PERFECT_CHERRY, item::ID_PERFECT_CHERRIES},
    {item::ID_DURIAN_TREE_GROWING_1, "DurianTree", item::ID_DURIAN},
    {item::ID_LEMON_TREE_GROWING_1, "LemonTree", item::ID_LEMON},
    {item::ID_LYCHEE_TREE_GROWING_1, "LycheeTree", item::ID_LYCHEE},
    {item::ID_MANGO_TREE_GROWING_1, "MangoTree", item::ID_MANGO},
    {item::ID_PERSIMMONS_TREE_GROWING_1, "PersimmonsTree", item::ID_PERSIMMON},
    {item::ID_MONEY_TREE_GROWING_1, "MoneyTree", item::ID_BELLS_1000},
    {item::ID_COCONUT_PALM_TREE_GROWING_1, "CoconutPalmTree", item::ID_COCONUT},
    {item::ID_BANANA_PALM_TREE_GROWING_1, "BananaPalmTree", item::ID_BANANA},
};

// one of the three
const u16 TREE_FLAGS_PERFECT_FRUIT = SvFgName::TREE_FLAG_PERFECT_FRUIT * 7;

const s32 PALM_FRUIT_NUM = 2;
const u32 DESIGN_OWNER_NUM = 8; // (SvFgName::Func304EA0)

const char* const STAGES[TREE_STAGE_NUM + 1] = {"Stage_1", "Stage_2", "Stage_3", "Stage_4", NULL};

const char* const PERFECT_STAGES[TREE_STAGE_NUM + 1] = {"PerfectStage_1", "PerfectStage_2", "PerfectStage_3", "PerfectStage_4",
                                                        "PerfectTree"};

bool IsPalm(const FruitTree& tree)
{
    return tree.fruit == item::ID_COCONUT || tree.fruit == item::ID_BANANA;
}

bool FindFruitTree(FieldObject* object, u16 number)
{
    const u16 id = MakeItem(number).id;
    for (const FruitTree& kind : FRUIT_TREES) {
        if (id < kind.stage || id > kind.stage + TREE_STAGE_NUM) {
            continue;
        }
        const s32 stage = id - kind.stage;
        const s16 drawing = (IsPalm(kind) ? DRAWING_PALM_1 : DRAWING_TREE_1) + stage;
        *object = {number, drawing, kind.label, STAGES[stage], 0, kind.fruit};
        if (number >= NUMBER_PERFECT) {
            object->ending = PERFECT_STAGES[stage];
            object->small = kind.perfectFruits;
        } else if (number >= NUMBER_ONE_PERFECT_FRUIT) {
            object->ending = "OnePerfectFruit";
            object->small = kind.perfectFruit;
        }
        return true;
    }
    return false;
}

// a design that belongs to another player has none
u16 GetDesignNumber(const SvFgName& item)
{
    for (u16 number = NUMBER_DESIGN; number < NUMBER_DESIGN + DESIGN_NUM; number++) {
        const SvFgName design = MakeItem(number);
        if (design.id == item.id && design.flags == item.flags) {
            return number;
        }
    }
    return leaf::CATALOG_GAP;
}

u16 GetTreeNumber(const SvFgName& tree)
{
    for (const FruitTree& kind : FRUIT_TREES) {
        if (tree.id < kind.stage || tree.id > kind.stage + TREE_STAGE_NUM || kind.perfectFruit == 0) {
            continue;
        }
        if ((tree.flags & SvFgName::TREE_FLAG_PERFECT) != 0) {
            return tree.id + NUMBER_PERFECT;
        }
        if (tree.id == kind.stage + TREE_STAGE_NUM && (tree.flags & TREE_FLAGS_PERFECT_FRUIT) != 0) {
            return tree.id + NUMBER_ONE_PERFECT_FRUIT;
        }
    }
    return tree.id;
}
} // namespace

const SvMyDesign* GetDesign(u16 number)
{
    const SvPlayer* player = SvGetCurrentPlayer();
    if (player == NULL) {
        return NULL;
    }
    return &player->designs.designs[player->designs.order[number - NUMBER_DESIGN] % DESIGN_NUM];
}

SvFgName MakeDesignItem(u16 number)
{
    // (guests have a save number too, and their designs are with the others)
    const SvPlayer* player = SvGetCurrentPlayer();
    const u32 owner = SvGetPlayerSaveNo(netgame::PLAYER_NO_MY_NO);
    if (player == NULL || owner >= DESIGN_OWNER_NUM) {
        return SvFgName(SvFgName::ID_EMPTY);
    }
    SvFgName item(item::ID_PATTERN);
    item.flags = owner << 4 | player->designs.order[number - NUMBER_DESIGN];
    return item;
}

SvFgName MakeItem(u16 number)
{
    if (IsDesign(number)) {
        return MakeDesignItem(number);
    }
    // (the items that can be carried begin above these numbers)
    const bool isVariant = number >= NUMBER_ONE_PERFECT_FRUIT && number <= NUMBER_PERFECT + SvFgName::ID_FIELD_OBJECT_MAX;
    SvFgName item(isVariant ? number & 0xFF : number);
    if (isVariant) {
        item.flags = number >= NUMBER_PERFECT ? SvFgName::TREE_FLAG_PERFECT : SvFgName::TREE_FLAG_PERFECT_FRUIT;
    }
    return item;
}

u16 GetNumber(const SvFgName& fieldItem)
{
    // (the highest bit: it is buried)
    SvFgName item(fieldItem);
    item.id &= SvFgName::ID_MASK;
    if (item.id == item::ID_PATTERN) {
        return GetDesignNumber(item);
    }
    if (item.id > SvFgName::ID_FIELD_OBJECT_MAX) {
        // (not what is wrapped or belongs to something larger)
        const bool isItem = item.id < SvFgName::ID_PRESENT_FIRST && itemcheck::IsPlaceable({item.id, 0}, true);
        return isItem ? item.id : leaf::CATALOG_GAP;
    }
    const u16 number = GetTreeNumber(item);
    FieldObject object;
    const bool isKnown = Find(&object, number) || SvFgName(item.id).GetPickedItem().id != SvFgName::ID_EMPTY;
    return isKnown ? number : leaf::CATALOG_GAP;
}

bool IsPassable(u16 id)
{
    return (id >= item::ID_RED_TULIPS && id <= item::ID_CLOVERS_WEED) || (id >= item::ID_WEED_A && id <= item::ID_WEED_D);
}

bool Find(FieldObject* out, u16 number)
{
    for (const FieldObject& object : FIELD_OBJECTS) {
        if (object.number == number) {
            *out = object;
            return true;
        }
    }
    return FindFruitTree(out, number);
}

const modelpicture::Model& GetModel(s32 drawing)
{
    return MODELS[drawing];
}

bool GetTreeFruit(TreeFruit* out, const SvFgName& tree, s32 index)
{
    // (as the game places them)
    static constexpr struct
    {
        f32 x;
        f32 y;
        f32 z;
    } OFFSETS[TREE_FRUIT_NUM] = {{16.0f, 46.0f, 18.0f}, {-16.0f, 46.0f, 18.0f}, {-1.2f, 67.0f, 2.0f}},
      PALM_OFFSETS[PALM_FRUIT_NUM] = {{9.5f, 34.0f, 6.0f}, {-6.0f, 32.0f, 8.0f}};

    for (const FruitTree& kind : FRUIT_TREES) {
        if (tree.id != kind.stage + TREE_STAGE_NUM) {
            continue;
        }
        const bool isPalm = IsPalm(kind);
        if (index >= (isPalm ? PALM_FRUIT_NUM : TREE_FRUIT_NUM)) {
            return false;
        }
        const auto& offset = isPalm ? PALM_OFFSETS[index] : OFFSETS[index];
        const bool isPerfect = kind.perfectFruit != 0 && ((tree.flags & SvFgName::TREE_FLAG_PERFECT) != 0 ||
                                                          (tree.flags & SvFgName::TREE_FLAG_PERFECT_FRUIT << index) != 0);
        out->item = isPerfect ? kind.perfectFruit : kind.fruit;
        out->offset = nn::math::VEC3(offset.x, offset.y, offset.z);
        out->isMirrored = isPalm && index == 0;
        return true;
    }
    return false;
}
} // namespace itemobject
