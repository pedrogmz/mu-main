// The cash shop catalog's selection, its descriptions and the wait for a purchase's answer.

#include <doctest.h>

#include "GameShop/PurchaseWait.h"
#include "GameShop/ShopCatalogSelection.h"
#include "GameShop/ShopDescription.h"

#include <string>
#include <utility>
#include <vector>

using GameShop::PurchaseWait;
using GameShop::ShopCatalog;
using GameShop::ShopCatalogSelection;
using GameShop::ShopCategory;
using GameShop::ShopOption;
using GameShop::ShopPackage;
using GameShop::ShopZone;

namespace
{
ShopPackage Package(int packageSeq, int optionCount)
{
    ShopPackage package;
    package.packageSeq = packageSeq;
    for (int i = 0; i < optionCount; ++i)
    {
        ShopOption option;
        option.priceSeq = packageSeq * 10 + i;
        package.options.push_back(option);
    }
    return package;
}

ShopCategory Category(std::vector<ShopPackage> packages)
{
    ShopCategory category;
    category.packages = std::move(packages);
    return category;
}

// Two coins: the first sells packages 1 and 2 in one category and 3 in another, the second sells 4.
ShopCatalog TwoCoins()
{
    ShopZone first;
    first.categories = {Category({Package(1, 1), Package(2, 3)}), Category({Package(3, 2)})};
    ShopZone second;
    second.categories = {Category({Package(4, 1)})};
    return {first, second};
}

std::vector<int> ListedPackages(const ShopCatalogSelection& selection)
{
    std::vector<int> sequences;
    for (const ShopPackage* package : selection.Packages())
        sequences.push_back(package->packageSeq);
    return sequences;
}
} // namespace

TEST_CASE("an empty catalog has nothing picked and nothing to pick [ui][ingameshop]")
{
    ShopCatalogSelection selection;
    selection.Load({});
    CHECK(selection.Zone() == nullptr);
    CHECK(selection.Package() == nullptr);
    CHECK(selection.Option() == nullptr);
    CHECK_FALSE(selection.SelectZone(1));
    CHECK_FALSE(selection.SelectCategory(1));
    CHECK_FALSE(selection.SelectPackage(1));
    CHECK_FALSE(selection.SelectOption(1));
}

TEST_CASE("the shop opens on every package of the first coin [ui][ingameshop]")
{
    ShopCatalogSelection selection;
    selection.Load(TwoCoins());
    CHECK(ListedPackages(selection) == std::vector<int>{1, 2, 3});
    REQUIRE(selection.Option() != nullptr);
    CHECK(selection.Option()->priceSeq == 10);
}

TEST_CASE("a category lists its own packages, and the first index lists them all again [ui][ingameshop]")
{
    ShopCatalogSelection selection;
    selection.Load(TwoCoins());
    CHECK(selection.SelectCategory(2));
    CHECK(ListedPackages(selection) == std::vector<int>{3});
    CHECK_FALSE(selection.SelectCategory(3));
    CHECK_FALSE(selection.SelectCategory(-1));
    CHECK(selection.SelectCategory(ShopCatalogSelection::kAllCategories));
    CHECK(ListedPackages(selection) == std::vector<int>{1, 2, 3});
}

TEST_CASE("picking a package starts at its first option, never at another package's [ui][ingameshop]")
{
    ShopCatalogSelection selection;
    selection.Load(TwoCoins());
    CHECK(selection.SelectPackage(1));
    CHECK(selection.SelectOption(2));
    CHECK(selection.Option()->priceSeq == 22);
    CHECK_FALSE(selection.SelectOption(3));
    CHECK(selection.SelectPackage(2));
    CHECK(selection.Option()->priceSeq == 30);
    CHECK_FALSE(selection.SelectPackage(3));
}

TEST_CASE("another coin starts at all of its packages [ui][ingameshop]")
{
    ShopCatalogSelection selection;
    selection.Load(TwoCoins());
    selection.SelectCategory(2);
    CHECK(selection.SelectZone(1));
    CHECK(selection.CategoryIndex() == ShopCatalogSelection::kAllCategories);
    CHECK(ListedPackages(selection) == std::vector<int>{4});
    CHECK_FALSE(selection.SelectZone(1));
    CHECK_FALSE(selection.SelectZone(2));
}

TEST_CASE("a description leaves out its bullets and the prices the options show [ui][ingameshop]")
{
    const auto lines = GameShop::DescriptionLines(
        L"-Attack speed +10#* 30% more EXP##150 Kryon Coin - 1Day#7Day - 700 Kryon Coin#Needs 3 Kryon Coin",
        L"Kryon Coin");
    CHECK(lines == std::vector<std::wstring>{L"Attack speed +10", L"30% more EXP", L"Needs 3 Kryon Coin"});
    CHECK(GameShop::DescriptionLines(L"", L"Kryon Coin").empty());
    CHECK(GameShop::DescriptionLines(L"-#*", L"Kryon Coin").empty());
    CHECK(GameShop::DescriptionLines(L"1Day - 5 Point", L"").size() == 1);
}

TEST_CASE("a purchase holds the next back until its answer, or until the answer is overdue [ui][ingameshop]")
{
    PurchaseWait wait;
    const PurchaseWait::Clock::time_point start{};
    CHECK_FALSE(wait.IsWaiting(start));
    wait.Start(start);
    CHECK(wait.IsWaiting(start));
    CHECK_FALSE(wait.IsWaiting(start + PurchaseWait::kTimeout));
    wait.Finish();
    CHECK_FALSE(wait.IsWaiting(start));
}
