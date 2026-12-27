#include "items/dItemCatalog.h"

#include <cstring>

#include "Item/item_Api.h"
#include "Sv/dSvFgName.h"
#include "Sv/dSvFgNameId.h"
#include "items/dItemBuilder.h"
#include "items/dItemObject.h"
#include "items/dItemPlace.h"
#include "items/dModelPicture.h"
#include "script/dWordFix.h"

namespace itemcatalog {
namespace {
const u32 NAME_LENGTH = 64; // (with the tags of the game)

constexpr u16 TREES[] = {
    item::ID_TREE_GROWING_1, item::ID_TREE_GROWING_2, item::ID_TREE_GROWING_3, item::ID_TREE_GROWING_4, item::ID_TREE,
    item::ID_CEDAR_GROWING_1, item::ID_CEDAR_GROWING_2, item::ID_CEDAR_GROWING_3, item::ID_CEDAR_GROWING_4, item::ID_CEDAR,
    item::ID_BAMBOO_GROWING_1, item::ID_BAMBOO_GROWING_2, item::ID_BAMBOO_GROWING_3, item::ID_BAMBOO,
    item::ID_DEAD_PERFECT_TREE,
};
// a row for each fruit: the four stages, the tree, the one with one perfect fruit. Below it the same with perfect fruit
constexpr u16 PERFECT_FRUIT_TREES[] = {
    item::ID_APPLE_TREE, item::ID_ORANGE_TREE, item::ID_PEAR_TREE, item::ID_PEACHES_TREE, item::ID_CHERRY_TREE,
};
constexpr u16 OTHER_FRUIT_TREES[] = {
    item::ID_DURIAN_TREE, item::ID_LEMON_TREE, item::ID_LYCHEE_TREE, item::ID_MANGO_TREE, item::ID_PERSIMMONS_TREE,
    item::ID_MONEY_TREE, item::ID_COCONUT_PALM_TREE, item::ID_BANANA_PALM_TREE,
};
struct FruitTrees
{
    static const u32 ROW_NUM = 2 * sizeof(PERFECT_FRUIT_TREES) / sizeof(u16) + sizeof(OTHER_FRUIT_TREES) / sizeof(u16);
    static const u32 COLUMN_NUM = 7;

    constexpr FruitTrees() : numbers()
    {
        u16* next = numbers;
        for (u16 tree : PERFECT_FRUIT_TREES) {
            next = AddRow(next, tree, tree + itemobject::NUMBER_ONE_PERFECT_FRUIT);
            next = AddRow(next, tree + itemobject::NUMBER_PERFECT, leaf::CATALOG_GAP);
        }
        for (u16 tree : OTHER_FRUIT_TREES) {
            next = AddRow(next, tree, leaf::CATALOG_GAP);
        }
    }
    static constexpr u16* AddRow(u16* next, u16 tree, u16 other)
    {
        for (u16 id = tree - itemobject::TREE_STAGE_NUM; id <= tree; id++) {
            *next++ = id;
        }
        *next++ = other;
        *next++ = leaf::CATALOG_GAP;
        return next;
    }

    u16 numbers[ROW_NUM * COLUMN_NUM];
};
constexpr FruitTrees FRUIT_TREES;
constexpr u16 BUSHES[] = {
    item::ID_HOLLY_BUSH, item::ID_PINK_AZALEA_BUSH, item::ID_WHITE_AZALEA_BUSH, item::ID_BLUE_HYDRANGEA_BUSH,
    item::ID_PINK_HYDRANGEA_BUSH, item::ID_RED_HIBISCUS_BUSH, item::ID_YELLOW_HIBISCUS_BUSH, item::ID_SWEET_OLIVE_BUSH,
    item::ID_HOLLY_BUSH_GROWING_1, item::ID_PINK_AZALEA_BUSH_GROWING_1, item::ID_WHITE_AZALEA_BUSH_GROWING_1,
    item::ID_BLUE_HYDRANGEA_BUSH_GROWING_1, item::ID_PINK_HYDRANGEA_BUSH_GROWING_1, item::ID_RED_HIBISCUS_BUSH_GROWING_1,
    item::ID_YELLOW_HIBISCUS_BUSH_GROWING_1, item::ID_SWEET_OLIVE_BUSH_GROWING_1,
};
constexpr u16 FLOWERS[] = {
    item::ID_RED_TULIPS, item::ID_WHITE_TULIPS, item::ID_YELLOW_TULIPS, item::ID_PINK_TULIPS, item::ID_PURPLE_TULIPS,
    item::ID_BLACK_TULIPS, item::ID_ORANGE_TULIPS, item::ID_WHITE_PANSIES, item::ID_YELLOW_PANSIES, item::ID_RED_PANSIES,
    item::ID_PURPLE_PANSIES, item::ID_ORANGE_PANSIES, item::ID_BLUE_PANSIES, item::ID_WHITE_COSMOS, item::ID_RED_COSMOS,
    item::ID_YELLOW_COSMOS, item::ID_PINK_COSMOS, item::ID_ORANGE_COSMOS, item::ID_BLACK_COSMOS, item::ID_RED_ROSES,
    item::ID_WHITE_ROSES, item::ID_YELLOW_ROSES, item::ID_PINK_ROSES, item::ID_ORANGE_ROSES, item::ID_PURPLE_ROSES,
    item::ID_BLACK_ROSES, item::ID_BLUE_ROSES, item::ID_GOLD_ROSES, item::ID_RED_CARNATIONS, item::ID_PINK_CARNATIONS,
    item::ID_WHITE_CARNATIONS, item::ID_WHITE_LILIES, item::ID_YELLOW_LILIES, item::ID_RED_LILIES, item::ID_ORANGE_LILIES,
    item::ID_PINK_LILIES, item::ID_BLACK_LILIES, item::ID_PURPLE_VIOLETS, item::ID_BLUE_VIOLETS, item::ID_WHITE_VIOLETS,
    item::ID_YELLOW_VIOLETS, item::ID_JACOBS_LADDER, item::ID_DANDELIONS, item::ID_DANDELION_PUFFS, item::ID_LUCKY_CLOVERS,
};
constexpr u16 GROUND[] = {
    item::ID_ROCK_A, item::ID_ROCK_B, item::ID_ROCK_C, item::ID_ROCK_D, item::ID_ROCK_E, item::ID_WEED_A, item::ID_WEED_B,
    item::ID_WEED_C, item::ID_WEED_D, item::ID_CLOVERS_WEED, item::ID_TREE_STUMP_HEART, item::ID_TREE_STUMP_BUTTERFLY,
    item::ID_TREE_STUMP_CITRUS, item::ID_TREE_STUMP_REDDS_LEAF, item::ID_TREE_STUMP_CROSS, item::ID_TREE_STUMP_TRIFORCE,
    item::ID_CEDAR_STUMP_STAR, item::ID_CEDAR_STUMP_CAT, item::ID_CEDAR_STUMP_FLOWER, item::ID_CEDAR_STUMP_LEAF,
    item::ID_CEDAR_STUMP_MUSICAL_NOTE, item::ID_CEDAR_STUMP_CLOVER, item::ID_RAFFLESIA,
};
constexpr u16 FRUITS[] = {
    item::ID_APPLE, item::ID_ORANGE, item::ID_PEAR, item::ID_PEACH, item::ID_CHERRY, item::ID_COCONUT, item::ID_DURIAN,
    item::ID_LEMON, item::ID_LYCHEE, item::ID_MANGO, item::ID_PERSIMMON, item::ID_BANANA, item::ID_BAMBOO_SHOOT,
    item::ID_PERFECT_APPLE, item::ID_PERFECT_ORANGE, item::ID_PERFECT_PEAR, item::ID_PERFECT_PEACH, item::ID_PERFECT_CHERRY,
    item::ID_ELEGANT_MUSHROOM, item::ID_ROUND_MUSHROOM, item::ID_SKINNY_MUSHROOM, item::ID_FLAT_MUSHROOM,
    item::ID_RARE_MUSHROOM, item::ID_FAMOUS_MUSHROOM, item::ID_APPLES, item::ID_ORANGES, item::ID_PEARS, item::ID_PEACHES,
    item::ID_CHERRIES, item::ID_COCONUTS, item::ID_DURIANS, item::ID_LEMONS, item::ID_LYCHEES, item::ID_MANGOES,
    item::ID_PERSIMMONS, item::ID_BANANAS, item::ID_BAMBOO_SHOOTS, item::ID_PERFECT_APPLES, item::ID_PERFECT_ORANGES,
    item::ID_PERFECT_PEARS, item::ID_PERFECT_PEACHES, item::ID_PERFECT_CHERRIES,
};
constexpr u16 BEACH[] = {
    item::ID_PEARL_OYSTER_SHELL, item::ID_CONCH_SHELL, item::ID_GIANT_CLAM_SHELL, item::ID_CORAL, item::ID_VENUS_COMB_SHELL,
    item::ID_SCALLOP_SHELL, item::ID_SEA_SNAIL_SHELL, item::ID_COWRIE_SHELL, item::ID_SAND_DOLLAR, item::ID_OYSTER_SHELL,
    item::ID_EMPTY_CAN, item::ID_BOOT, item::ID_OLD_TIRE,
};
constexpr u16 OTHERS[] = {
    item::ID_SHOVEL, item::ID_SILVER_SHOVEL, item::ID_GOLDEN_SHOVEL, item::ID_AXE, item::ID_SILVER_AXE, item::ID_GOLDEN_AXE,
    item::ID_NET, item::ID_SILVER_NET, item::ID_GOLDEN_NET, item::ID_FISHING_ROD, item::ID_SILVER_ROD, item::ID_GOLDEN_ROD,
    item::ID_WATERING_CAN, item::ID_SILVER_CAN, item::ID_GOLDEN_CAN, item::ID_SLINGSHOT, item::ID_SILVER_SLINGSHOT,
    item::ID_GOLDEN_SLINGSHOT, item::ID_TOY_HAMMER, item::ID_MEGAPHONE, item::ID_TIMER, item::ID_BELLS_1000,
    item::ID_BELLS_5000, item::ID_BELLS_10000, item::ID_BELLS_30000, item::ID_BELLS_50000, item::ID_BELLS_99000,
    item::ID_FERTILIZER, item::ID_SAPLING, item::ID_CEDAR_SAPLING, item::ID_PITFALL_SEED, item::ID_TRICKY_PITFALL_SEED,
    item::ID_GOLD_NUGGET, item::ID_SILVER_NUGGET, item::ID_RUBY, item::ID_SAPPHIRE, item::ID_EMERALD, item::ID_AMETHYST,
    item::ID_SNOWFLAKE, item::ID_RED_FEATHER, item::ID_BLUE_FEATHER, item::ID_GREEN_FEATHER, item::ID_YELLOW_FEATHER,
    item::ID_PURPLE_FEATHER, item::ID_WHITE_FEATHER, item::ID_PINK_FEATHER, item::ID_RAINBOW_FEATHER, item::ID_BEEHIVE,
    item::ID_TURNIPS_100, item::ID_SPOILED_TURNIPS, item::ID_MEDICINE, item::ID_CANDY, item::ID_LOLLIPOP,
    item::ID_CHOCOLATE_HEART, item::ID_CHOCOLATE_COIN, item::ID_SPARKLER, item::ID_ROMAN_CANDLE, item::ID_PARTY_POPPER,
    item::ID_BUBBLE_WAND, item::ID_FOUNTAIN_FIREWORK, item::ID_WINNING_TICKET, item::ID_GRAND_PRIZE_TICKET,
};

constexpr u16 DESIGNS[] = {
    itemobject::NUMBER_DESIGN + 0, itemobject::NUMBER_DESIGN + 1, itemobject::NUMBER_DESIGN + 2, itemobject::NUMBER_DESIGN + 3,
    itemobject::NUMBER_DESIGN + 4, itemobject::NUMBER_DESIGN + 5, itemobject::NUMBER_DESIGN + 6, itemobject::NUMBER_DESIGN + 7,
    itemobject::NUMBER_DESIGN + 8, itemobject::NUMBER_DESIGN + 9,
};
static_assert(sizeof(DESIGNS) / sizeof(u16) == itemobject::DESIGN_NUM);

constexpr leaf::CatalogGroup GROUPS[] = {
    leaf::CatalogGroup("Group_Trees", TREES).Picture(item::ID_TREE),
    leaf::CatalogGroup("Group_FruitTrees", FRUIT_TREES.numbers).Picture(item::ID_APPLE_TREE),
    leaf::CatalogGroup("Group_Bushes", BUSHES).Picture(item::ID_RED_HIBISCUS_BUSH),
    leaf::CatalogGroup("Group_Flowers", FLOWERS).Picture(item::ID_WHITE_ROSES),
    leaf::CatalogGroup("Group_Ground", GROUND),
    leaf::CatalogGroup("Group_Fruits", FRUITS).Picture(item::ID_ELEGANT_MUSHROOM),
    leaf::CatalogGroup("Group_Beach", BEACH).Picture(item::ID_CONCH_SHELL),
    leaf::CatalogGroup("Group_Others", OTHERS),
    leaf::CatalogGroup("Group_Designs", DESIGNS),
};

// (a title can fill its whole place, without an end)
void CopyTitle(script::IWord* name, const SvMyDesign* design)
{
    char16* text = name->GetWord();
    for (u32 i = 0; design != NULL && i < SvMyDesign::TITLE_LENGTH && i + 1 < name->GetSize() && design->title[i] != 0; i++) {
        *text++ = design->title[i];
    }
    *text = 0;
}

leaf::CatalogName GetName(u16 number, script::IWord* name)
{
    if (itemobject::IsDesign(number)) {
        CopyTitle(name, itemobject::GetDesign(number));
        return NULL;
    }
    itemobject::FieldObject object;
    const bool isObject = itemobject::Find(&object, number);
    if (isObject && object.label != NULL) {
        return leaf::CatalogName(object.label, object.ending);
    }
    // (a flower of the field is another item than one in the pocket)
    const SvFgName item(isObject ? object.nameItem : number);
    script::WordFix<NAME_LENGTH> word;
    item::GetName(&word, item.GetPickedItem(), NULL);
    name->Copy(word);
    return NULL;
}

leaf::CatalogPicture GetPicture(u16 number)
{
    if (itemobject::IsDesign(number)) {
        return leaf::CatalogPicture(itemobject::DRAWING_NUM + (number - itemobject::NUMBER_DESIGN));
    }
    itemobject::FieldObject object;
    if (itemobject::Find(&object, number)) {
        return leaf::CatalogPicture(object.drawing, object.small != 0 ? SvFgName(object.small).GetIconName() : NULL);
    }
    return leaf::CatalogPicture(SvFgName(number).GetPickedItem().GetIconName());
}

// (with a border, as the other pictures are not cut at their edges)
void DrawDesign(const SvMyDesign* design, leaf::CatalogPixel* pixels)
{
    const s32 SIZE = leaf::Catalog::PICTURE_SIZE;
    const s32 DESIGN_SIZE = SvMyDesign::SIZE;
    const s32 BORDER = 2;
    const s32 INNER_SIZE = SIZE - 2 * BORDER;
    std::memset(pixels, 0, SIZE * SIZE * sizeof(*pixels));
    for (s32 y = 0; design != NULL && y < INNER_SIZE; y++) {
        for (s32 x = 0; x < INNER_SIZE; x++) {
            const s32 designX = x * DESIGN_SIZE / INNER_SIZE;
            const s32 designY = y * DESIGN_SIZE / INNER_SIZE;
            const u32 color = design->pattern[0][designY][designX / 8] >> (designX % 8 * 4) & 15;
            // (as SvMyDesign::DrawToTexture)
            const u16 value = design->GetPixelValue(color == SvMyDesign::COLOR_TRANSPARENT ? 0 : color);
            leaf::CatalogPixel& pixel = pixels[(y + BORDER) * SIZE + x + BORDER];
            pixel.r = (value >> 12) * 17;
            pixel.g = (value >> 8 & 15) * 17;
            pixel.b = (value >> 4 & 15) * 17;
            pixel.a = 255;
        }
    }
}

bool Draw(s32 drawing, leaf::CatalogPixel* pixels)
{
    if (drawing >= itemobject::DRAWING_NUM) {
        DrawDesign(itemobject::GetDesign(itemobject::NUMBER_DESIGN + (drawing - itemobject::DRAWING_NUM)), pixels);
        return true;
    }
    return modelpicture::Draw(itemobject::GetModel(drawing), pixels);
}
} // namespace

constexpr leaf::Catalog ITEMS = leaf::Catalog(GROUPS, GetName, GetPicture, itemplace::Place)
                                    .File("Layout/ItemWin/item_icon_tex.arc")
                                    .Drawings(Draw, itemobject::DRAWING_NUM, itemobject::DRAWING_VERSION, modelpicture::End)
                                    .ChangingDrawings(itemobject::DESIGN_NUM)
                                    .Favorites()
                                    .Builder(&itembuilder::BUILDER);
} // namespace itemcatalog
