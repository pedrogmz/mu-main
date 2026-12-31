// The drop rules the inventory's drop preview shares with its release (#1158): the preview colours a cell green only
// where releasing the held item acts on the item there.

#include "stdafx.h"

#include "doctest.h"

#include "../data/ClientDataScope.h"
#include "../data/ShippedItemsScope.h"
#include "UI/Inventory/JewelDropRules.h"

#include <string>

using UI::Inventory::DropCell;
using UI::Inventory::DropPreviewClass;
using UI::Inventory::JewelAppliesTo;

namespace
{
constexpr int LuckyHelm = ITEM_HELM + 62;
constexpr int LowerRefineStone = ITEM_POTION + 43;
constexpr int LuckyItemDurabilityPotion = ITEM_POTION + 160;
constexpr int LuckyItemRefinePotion = ITEM_POTION + 161;
constexpr int WornFenrirDurability = 200;
constexpr int FullFenrirDurability = 255;

ITEM Item(int type, int level = 0, int durability = 1)
{
    ITEM item{};
    item.Type = static_cast<short>(type);
    item.Level = level;
    item.Durability = static_cast<BYTE>(durability);
    return item;
}
} // namespace

TEST_CASE("A Jewel of Life acts on a normal weapon, so its drop shows green [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM life = Item(ITEM_JEWEL_OF_LIFE);
    const ITEM sword = Item(ITEM_SHORT_SWORD);
    CHECK(JewelAppliesTo(&life, &sword));

    // Arrows and items that aren't gear take no jewel.
    const ITEM arrows = Item(ITEM_ARROWS);
    const ITEM apple = Item(ITEM_APPLE);
    CHECK_FALSE(JewelAppliesTo(&life, &arrows));
    CHECK_FALSE(JewelAppliesTo(&life, &apple));
}

TEST_CASE("Bless acts below +6 and Soul below +9 [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM bless = Item(ITEM_JEWEL_OF_BLESS);
    const ITEM soul = Item(ITEM_JEWEL_OF_SOUL);
    const ITEM plusFive = Item(ITEM_SHORT_SWORD, 5);
    const ITEM plusSix = Item(ITEM_SHORT_SWORD, 6);
    const ITEM plusEight = Item(ITEM_SHORT_SWORD, 8);
    const ITEM plusNine = Item(ITEM_SHORT_SWORD, 9);

    CHECK(JewelAppliesTo(&bless, &plusFive));
    CHECK_FALSE(JewelAppliesTo(&bless, &plusSix));
    CHECK(JewelAppliesTo(&soul, &plusEight));
    CHECK_FALSE(JewelAppliesTo(&soul, &plusNine));
}

TEST_CASE("Bless repairs a worn Horn of Fenrir before the gear rules apply [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM bless = Item(ITEM_JEWEL_OF_BLESS);
    const ITEM wornHorn = Item(ITEM_HORN_OF_FENRIR, 0, WornFenrirDurability);
    const ITEM fullHorn = Item(ITEM_HORN_OF_FENRIR, 0, FullFenrirDurability);
    CHECK(UI::Inventory::IsFenrirHornRepair(&bless, &wornHorn));
    CHECK(JewelAppliesTo(&bless, &wornHorn));
    CHECK_FALSE(JewelAppliesTo(&bless, &fullHorn));
}

TEST_CASE("On a lucky item only the two lucky item potions act [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM helm = Item(LuckyHelm, 0, 1);
    const ITEM brokenHelm = Item(LuckyHelm, 0, 0);
    const ITEM bless = Item(ITEM_JEWEL_OF_BLESS);
    const ITEM durabilityPotion = Item(LuckyItemDurabilityPotion);
    const ITEM refinePotion = Item(LuckyItemRefinePotion);

    CHECK_FALSE(JewelAppliesTo(&bless, &helm));
    CHECK(JewelAppliesTo(&durabilityPotion, &helm));
    CHECK_FALSE(JewelAppliesTo(&durabilityPotion, &brokenHelm));
    CHECK(JewelAppliesTo(&refinePotion, &helm));

    // The lucky item potions act on nothing else.
    const ITEM sword = Item(ITEM_SHORT_SWORD);
    CHECK_FALSE(JewelAppliesTo(&durabilityPotion, &sword));
}

TEST_CASE("A refining stone acts only on an item with a harmony option [ui][inventory]")
{
    ShippedItemsScope items;
    const ITEM stone = Item(LowerRefineStone);
    ITEM sword = Item(ITEM_SHORT_SWORD);
    CHECK_FALSE(JewelAppliesTo(&stone, &sword));
    sword.Jewel_Of_Harmony_Option = 1;
    CHECK(JewelAppliesTo(&stone, &sword));
}

TEST_CASE("The preview class of a cell under the held item [ui][inventory]")
{
    CHECK(std::string(DropPreviewClass(DropCell{false, false, false, false})) == "drop-free");
    CHECK(std::string(DropPreviewClass(DropCell{false, true, false, false})) == "drop-blocked");
    CHECK(std::string(DropPreviewClass(DropCell{false, false, true, true})) == "drop-valid");
    CHECK(std::string(DropPreviewClass(DropCell{false, false, true, false})) == "drop-invalid");
    CHECK(std::string(DropPreviewClass(DropCell{true, false, true, true})) == "drop-invalid");
    CHECK(std::string(DropPreviewClass(DropCell{true, false, false, false})) == "drop-invalid");
}

TEST_CASE("The equipment jewels act on worn equipment, each with its own limits [ui][inventory]")
{
    ShippedItemsScope items;
    // The slot in which an item is worn comes from the item data.
    ClientDataScope client(std::filesystem::path(MU_TEST_DATA_DIR).parent_path());
    std::string errorMessage;
    REQUIRE(g_ItemDataHandler.Load(errorMessage));
    const ITEM mystery = Item(ITEM_JEWEL_OF_MYSTERY);
    const ITEM sword = Item(ITEM_SHORT_SWORD);
    const ITEM horn = Item(ITEM_HORN_OF_FENRIR);
    CHECK(JewelAppliesTo(&mystery, &sword));
    CHECK(JewelAppliesTo(&mystery, &horn));
    const ITEM arrows = Item(ITEM_ARROWS);
    const ITEM apple = Item(ITEM_APPLE);
    CHECK_FALSE(JewelAppliesTo(&mystery, &arrows));
    CHECK_FALSE(JewelAppliesTo(&mystery, &apple));
    ITEM rented = sword;
    rented.bPeriodItem = true;
    CHECK_FALSE(JewelAppliesTo(&mystery, &rented));

    const ITEM levelJewel = Item(ITEM_JEWEL_OF_LEVEL);
    const ITEM plusEight = Item(ITEM_SHORT_SWORD, 8);
    const ITEM plusNine = Item(ITEM_SHORT_SWORD, 9);
    const ITEM plusFourteen = Item(ITEM_SHORT_SWORD, 14);
    const ITEM plusFifteen = Item(ITEM_SHORT_SWORD, 15);
    CHECK_FALSE(JewelAppliesTo(&levelJewel, &plusEight));
    CHECK(JewelAppliesTo(&levelJewel, &plusNine));
    CHECK(JewelAppliesTo(&levelJewel, &plusFourteen));
    CHECK_FALSE(JewelAppliesTo(&levelJewel, &plusFifteen));

    const ITEM luck = Item(ITEM_JEWEL_OF_LUCK);
    ITEM lucky = sword;
    lucky.HasLuck = true;
    CHECK(JewelAppliesTo(&luck, &sword));
    CHECK_FALSE(JewelAppliesTo(&luck, &lucky));

    const ITEM socket = Item(ITEM_JEWEL_OF_SOCKET);
    ITEM full = sword;
    full.SocketCount = MAX_SOCKETS;
    CHECK(JewelAppliesTo(&socket, &horn));
    CHECK_FALSE(JewelAppliesTo(&socket, &full));

    const ITEM rebirth = Item(ITEM_JEWEL_OF_REBIRTH);
    const ITEM cleansing = Item(ITEM_JEWEL_OF_CLEANSING);
    ITEM fixed = sword;
    fixed.RarityCount = 1;
    fixed.RarityNumber[0] = 128;
    ITEM rolled = fixed;
    rolled.RarityNumber[0] = 1;
    ITEM twoRarities = rolled;
    twoRarities.RarityCount = MAX_ITEM_RARITIES;
    CHECK(JewelAppliesTo(&mystery, &rolled));
    CHECK_FALSE(JewelAppliesTo(&mystery, &twoRarities));
    CHECK_FALSE(JewelAppliesTo(&rebirth, &sword));
    CHECK_FALSE(JewelAppliesTo(&rebirth, &fixed));
    CHECK(JewelAppliesTo(&rebirth, &rolled));
    CHECK_FALSE(JewelAppliesTo(&cleansing, &sword));
    CHECK(JewelAppliesTo(&cleansing, &fixed));
}
