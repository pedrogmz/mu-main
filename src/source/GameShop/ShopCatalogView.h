#pragma once

#include "GameShop/ShopCatalogSelection.h"

#include <RmlUi/Core/Types.h>

#include <vector>

namespace Rml
{
class DataModelConstructor;
}

// What a theme with the CashShopCatalog capability (UI/RmlBridge/RmlTheme.h) shows in the cash
// shop: one coin's categories, all the packages of the picked one, and beside them the picked
// package with its options and its price. The document reads it as `catalog`.
namespace GameShop
{
// The player's balance of each coin the script can ask for.
struct ShopBalances
{
    double coins = 0;
    double prepaidCoins = 0;
    double goblinPoints = 0;

    // The balance a package's cash type is paid from.
    [[nodiscard]] double Of(int cashType) const;

    bool operator==(const ShopBalances&) const = default;
};

struct ShopCatalogStatus
{
    ShopBalances balances;
    // The storage instead of the shop.
    bool storageOpen = false;
    // The items waiting in the storage, or none known yet.
    int storedItems = 0;
    // A purchase the server hasn't answered yet.
    bool buying = false;
    // The package just bought; empty shows no message.
    std::wstring boughtName;

    bool operator==(const ShopCatalogStatus&) const = default;
};

struct ShopCatalogModel
{
    struct Coin
    {
        Rml::String name;
        Rml::String balance;
        bool selected = false;
    };
    struct Category
    {
        Rml::String name;
        Rml::String count;
        bool selected = false;
    };
    struct Card
    {
        Rml::String name;
        // "from", for a package with several prices.
        Rml::String from;
        Rml::String price;
        bool selected = false;
    };
    struct Option
    {
        Rml::String label;
        Rml::String price;
        bool selected = false;
    };

    Rml::String title;
    Rml::String storageTab;
    bool storageOpen = false;
    std::vector<Coin> coins;
    std::vector<Category> categories;
    std::vector<Card> cards;

    // The picked package.
    bool hasPackage = false;
    Rml::String name;
    std::vector<Rml::String> description;
    std::vector<Option> options;
    // What the purchase leaves, or what is missing for it.
    Rml::String remainingLabel;
    Rml::String remaining;
    bool tooExpensive = false;
    Rml::String buyLabel;
    bool canBuy = false;
    Rml::String giftLabel;
    bool canGift = false;
    Rml::String message;

    Rml::String boughtTab;
    Rml::String giftsTab;
    Rml::String storageEmpty;
    Rml::String storageHint;
};

[[nodiscard]] ShopCatalogModel MakeShopCatalogModel(const ShopCatalogSelection& selection,
                                                    const ShopCatalogStatus& status);

// Whether the picked option can be bought now.
[[nodiscard]] bool CanBuy(const ShopCatalogSelection& selection, const ShopCatalogStatus& status);

// A price with its coin's short name, as every price in the catalog reads.
[[nodiscard]] std::wstring PriceText(double price, int cashType);

void BindShopCatalogModel(Rml::DataModelConstructor& constructor, ShopCatalogModel& model);
} // namespace GameShop
