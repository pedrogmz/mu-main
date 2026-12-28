#include "stdafx.h"
#include "I18N/All.h"

#include "GameShop/ShopCatalogView.h"

#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzInventory.h"

#include <RmlUi/Core/DataModelHandle.h>

#include <cmath>
#include <numeric>

namespace GameShop
{
namespace
{
// The cash types of the script's packages (IBSPackage.txt); any other is paid in goblin points.
constexpr int kCoinCashType = 508;
constexpr int kPrepaidCashType = 509;

Rml::String Narrow(const std::wstring& text)
{
    return StringUtils::WideToNarrow(text.c_str());
}

std::wstring Amount(double amount)
{
    wchar_t text[MAX_TEXT_LENGTH] = {};
    ConvertGold(amount, text);
    return text;
}

std::wstring Format(const wchar_t* format, const std::wstring& argument)
{
    wchar_t text[MAX_TEXT_LENGTH] = {};
    mu_swprintf(text, format, argument.c_str());
    return text;
}

bool IsCoin(int cashType)
{
    return cashType == kCoinCashType || cashType == kPrepaidCashType;
}

void AddCoins(ShopCatalogModel& model, const ShopCatalogSelection& selection, const ShopBalances& balances)
{
    int index = 0;
    for (const ShopZone& zone : selection.Catalog())
    {
        const bool selected = index++ == selection.ZoneIndex();
        model.coins.push_back({Narrow(zone.name), Narrow(Amount(balances.Of(zone.cashType))), selected});
    }
}

void AddCategories(ShopCatalogModel& model, const ShopCatalogSelection& selection)
{
    const ShopZone* zone = selection.Zone();
    if (zone == nullptr)
        return;
    const auto add = [&](const std::wstring& name, std::size_t count)
    {
        const bool selected = static_cast<int>(model.categories.size()) == selection.CategoryIndex();
        model.categories.push_back({Narrow(name), std::to_string(count), selected});
    };
    const auto countPackages = [](std::size_t sum, const ShopCategory& category)
    { return sum + category.packages.size(); };
    add(I18N::Game::CashShopCategoryAll,
        std::accumulate(zone->categories.begin(), zone->categories.end(), std::size_t{0}, countPackages));
    for (const ShopCategory& category : zone->categories)
        add(category.name, category.packages.size());
}

void AddCards(ShopCatalogModel& model, const ShopCatalogSelection& selection)
{
    int index = 0;
    for (const ShopPackage* package : selection.Packages())
    {
        ShopCatalogModel::Card card;
        card.name = Narrow(package->name);
        if (package->options.size() > 1)
            card.from = Narrow(I18N::Game::CashShopPriceFrom);
        card.price = Narrow(PriceText(package->options.front().price, package->cashType));
        card.selected = index++ == selection.PackageIndex();
        model.cards.push_back(std::move(card));
    }
}

void AddDetails(ShopCatalogModel& model, const ShopCatalogSelection& selection, const ShopCatalogStatus& status)
{
    const ShopPackage* package = selection.Package();
    const ShopOption* picked = selection.Option();
    if (package == nullptr || picked == nullptr)
        return;
    model.hasPackage = true;
    model.name = Narrow(package->name);
    for (const std::wstring& line : package->description)
        model.description.push_back(Narrow(line));
    for (const ShopOption& option : package->options)
        model.options.push_back(
            {Narrow(option.label), Narrow(PriceText(option.price, package->cashType)), &option == picked});

    const double left = status.balances.Of(package->cashType) - picked->price;
    model.tooExpensive = left < 0;
    model.remainingLabel = Narrow(left < 0 ? I18N::Game::CashShopMissing : I18N::Game::CashShopRemaining);
    model.remaining = Narrow(PriceText(std::abs(left), package->cashType));
    model.buyLabel = Narrow(Format(I18N::Game::CashShopBuyFor, PriceText(picked->price, package->cashType)));
    model.canBuy = CanBuy(selection, status);
    model.canGift = package->giftable && model.canBuy;
}
} // namespace

double ShopBalances::Of(int cashType) const
{
    if (cashType == kCoinCashType)
        return coins;
    return cashType == kPrepaidCashType ? prepaidCoins : goblinPoints;
}

std::wstring PriceText(double price, int cashType)
{
    const wchar_t* unit = IsCoin(cashType) ? I18N::Game::CashShopCoinShort : I18N::Game::CashShopPointsShort;
    return Amount(price) + L" " + unit;
}

bool CanBuy(const ShopCatalogSelection& selection, const ShopCatalogStatus& status)
{
    const ShopPackage* package = selection.Package();
    const ShopOption* option = selection.Option();
    return package != nullptr && option != nullptr && !status.buying &&
           status.balances.Of(package->cashType) >= option->price;
}

ShopCatalogModel MakeShopCatalogModel(const ShopCatalogSelection& selection, const ShopCatalogStatus& status)
{
    ShopCatalogModel model;
    model.title = Narrow(I18N::Game::CashShopTitle);
    model.storageTab = Narrow(I18N::Game::CashShopMyStorage);
    if (status.storedItems > 0)
        model.storageTab += " (" + std::to_string(status.storedItems) + ")";
    model.storageOpen = status.storageOpen;
    AddCoins(model, selection, status.balances);
    AddCategories(model, selection);
    AddCards(model, selection);
    AddDetails(model, selection, status);
    model.giftLabel = Narrow(I18N::Game::CashShopSendGift);
    if (!status.boughtName.empty())
        model.message = Narrow(Format(I18N::Game::CashShopBought, status.boughtName));
    model.boughtTab = Narrow(I18N::Game::CashShopStoragePurchases);
    model.giftsTab = Narrow(I18N::Game::CashShopStorageGifts);
    model.storageEmpty = Narrow(I18N::Game::CashShopStorageEmpty);
    model.storageHint = Narrow(I18N::Game::CashShopStorageHint);
    return model;
}

void BindShopCatalogModel(Rml::DataModelConstructor& constructor, ShopCatalogModel& model)
{
    auto coin = constructor.RegisterStruct<ShopCatalogModel::Coin>();
    coin.RegisterMember("name", &ShopCatalogModel::Coin::name);
    coin.RegisterMember("balance", &ShopCatalogModel::Coin::balance);
    coin.RegisterMember("selected", &ShopCatalogModel::Coin::selected);
    constructor.RegisterArray<std::vector<ShopCatalogModel::Coin>>();
    auto category = constructor.RegisterStruct<ShopCatalogModel::Category>();
    category.RegisterMember("name", &ShopCatalogModel::Category::name);
    category.RegisterMember("count", &ShopCatalogModel::Category::count);
    category.RegisterMember("selected", &ShopCatalogModel::Category::selected);
    constructor.RegisterArray<std::vector<ShopCatalogModel::Category>>();
    auto card = constructor.RegisterStruct<ShopCatalogModel::Card>();
    card.RegisterMember("name", &ShopCatalogModel::Card::name);
    card.RegisterMember("from", &ShopCatalogModel::Card::from);
    card.RegisterMember("price", &ShopCatalogModel::Card::price);
    card.RegisterMember("selected", &ShopCatalogModel::Card::selected);
    constructor.RegisterArray<std::vector<ShopCatalogModel::Card>>();
    auto option = constructor.RegisterStruct<ShopCatalogModel::Option>();
    option.RegisterMember("label", &ShopCatalogModel::Option::label);
    option.RegisterMember("price", &ShopCatalogModel::Option::price);
    option.RegisterMember("selected", &ShopCatalogModel::Option::selected);
    constructor.RegisterArray<std::vector<ShopCatalogModel::Option>>();
    constructor.RegisterArray<std::vector<Rml::String>>();

    auto catalog = constructor.RegisterStruct<ShopCatalogModel>();
    catalog.RegisterMember("title", &ShopCatalogModel::title);
    catalog.RegisterMember("storage_tab", &ShopCatalogModel::storageTab);
    catalog.RegisterMember("storage_open", &ShopCatalogModel::storageOpen);
    catalog.RegisterMember("coins", &ShopCatalogModel::coins);
    catalog.RegisterMember("categories", &ShopCatalogModel::categories);
    catalog.RegisterMember("cards", &ShopCatalogModel::cards);
    catalog.RegisterMember("has_package", &ShopCatalogModel::hasPackage);
    catalog.RegisterMember("name", &ShopCatalogModel::name);
    catalog.RegisterMember("description", &ShopCatalogModel::description);
    catalog.RegisterMember("options", &ShopCatalogModel::options);
    catalog.RegisterMember("remaining_label", &ShopCatalogModel::remainingLabel);
    catalog.RegisterMember("remaining", &ShopCatalogModel::remaining);
    catalog.RegisterMember("too_expensive", &ShopCatalogModel::tooExpensive);
    catalog.RegisterMember("buy_label", &ShopCatalogModel::buyLabel);
    catalog.RegisterMember("can_buy", &ShopCatalogModel::canBuy);
    catalog.RegisterMember("gift_label", &ShopCatalogModel::giftLabel);
    catalog.RegisterMember("can_gift", &ShopCatalogModel::canGift);
    catalog.RegisterMember("message", &ShopCatalogModel::message);
    catalog.RegisterMember("bought_tab", &ShopCatalogModel::boughtTab);
    catalog.RegisterMember("gifts_tab", &ShopCatalogModel::giftsTab);
    catalog.RegisterMember("storage_empty", &ShopCatalogModel::storageEmpty);
    catalog.RegisterMember("storage_hint", &ShopCatalogModel::storageHint);
    constructor.Bind("catalog", &model);
}
} // namespace GameShop
