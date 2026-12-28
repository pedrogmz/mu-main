#include "stdafx.h"
#include "I18N/All.h"

#ifdef KJH_ADD_INGAMESHOP_UI_SYSTEM

#include "GameShop/InGameShopSystem.h"
#include "GameShop/ShopCatalogLoader.h"
#include "GameShop/ShopDescription.h"

#include <array>
#include <cwchar>
#include <string_view>
#include <utility>

namespace GameShop
{
namespace
{
constexpr int kRootCategory = 1;
constexpr int kEventCategoryFlag = 199;
constexpr int kGiftableFlag = 184;

using Attribute = CInGameShopSystem::IGS_PRODUCT_ATTRIBUTE_TYPE;

struct AttributeValue
{
    int value = 0;
    std::wstring text;
};

// Reads one product's attributes: those of one of its prices, or of the product when priceSeq is 0.
class ProductReader
{
public:
    ProductReader(CInGameShopSystem& system, int productSeq, int priceSeq)
        : m_system(system), m_productSeq(productSeq), m_priceSeq(priceSeq)
    {
    }

    AttributeValue Read(Attribute attribute) const
    {
        AttributeValue result;
        wchar_t text[MAX_TEXT_LENGTH] = {};
        if (m_priceSeq > 0)
            m_system.GetProductInfoFromPriceSeq(m_productSeq, m_priceSeq, attribute, result.value, text);
        else
            m_system.GetProductInfoFromProductSeq(m_productSeq, attribute, result.value, text);
        result.text = text;
        return result;
    }

private:
    CInGameShopSystem& m_system;
    int m_productSeq;
    int m_priceSeq;
};

std::wstring Format(const wchar_t* format, int value)
{
    wchar_t text[MAX_TEXT_LENGTH] = {};
    mu_swprintf(text, format, value);
    return text;
}

// The script names its categories in English.
std::wstring CategoryName(std::wstring_view scriptName)
{
    const std::array<std::pair<std::wstring_view, const wchar_t*>, 8> names = {{
        {L"Special", I18N::Game::CashShopCategorySpecial},
        {L"Accessory", I18N::Game::CashShopCategoryTalismans},
        {L"Buff", I18N::Game::CashShopCategoryBuffs},
        {L"Pet", I18N::Game::CashShopCategoryPets},
        {L"Equipment", I18N::Game::CashShopCategoryEquipment},
        {L"Ticket", I18N::Game::CashShopCategoryTickets},
        {L"Potion", I18N::Game::CashShopCategoryPotions},
        {L"Box", I18N::Game::CashShopCategoryBoxes},
    }};
    for (const auto& [script, translated] : names)
    {
        if (script == scriptName)
            return translated;
    }
    return std::wstring(scriptName);
}

std::wstring PeriodText(const ProductReader& product)
{
    const AttributeValue period = product.Read(Attribute::IGS_PRODUCT_ATT_TYPE_USE_LIMIT_PERIOD);
    if (period.value <= 0)
        return L"-";
    if (period.text != I18N::Game::Day)
        return std::to_wstring(period.value) + L" " + period.text;
    return period.value == 1 ? I18N::Game::CashShopOneDay : Format(I18N::Game::CashShopDays, period.value);
}

// What sets this option apart from the package's others: how many, how long or how likely.
std::wstring OptionLabel(const ProductReader& product, const std::wstring& period)
{
    const int quantity = product.Read(Attribute::IGS_PRODUCT_ATT_TYPE_NUM).value;
    if (quantity > 0)
        return quantity == 1 ? I18N::Game::CashShopOneUnit : Format(I18N::Game::CashShopUnits, quantity);
    const AttributeValue rate = product.Read(Attribute::IGS_PRODUCT_ATT_TYPE_RATE);
    if (rate.value > 0)
        return L"+" + std::to_wstring(rate.value) + L" " + rate.text;
    return period;
}

ShopOption MakeOption(const ProductReader& product)
{
    ShopOption option;
    option.period = PeriodText(product);
    option.label = OptionLabel(product, option.period);
    return option;
}

std::vector<ShopOption> Options(CInGameShopSystem& system, CShopPackage& package)
{
    int productSeq = 0;
    package.SetProductSeqFirst();
    package.GetProductSeqNext(productSeq);

    std::vector<ShopOption> options;
    if (package.PriceCount > 1)
    {
        int priceSeq = 0;
        package.SetPriceSeqFirst();
        while (package.GetPriceSeqNext(priceSeq))
        {
            const ProductReader product(system, productSeq, priceSeq);
            ShopOption option = MakeOption(product);
            option.priceSeq = priceSeq;
            option.itemCode = static_cast<std::uint16_t>(product.Read(Attribute::IGS_PRODUCT_ATT_TYPE_ITEMCODE).value);
            option.price = product.Read(Attribute::IGS_PRODUCT_ATT_TYPE_PRICE).value;
            options.push_back(std::move(option));
        }
    }
    if (options.empty())
    {
        ShopOption option = MakeOption(ProductReader(system, productSeq, 0));
        option.itemCode = static_cast<std::uint16_t>(_wtoi(package.InGamePackageID));
        option.price = package.Price;
        options.push_back(std::move(option));
    }
    return options;
}

ShopPackage MakePackage(CInGameShopSystem& system, CShopPackage& source)
{
    ShopPackage package;
    package.packageSeq = source.PackageProductSeq;
    package.displaySeq = source.ProductDisplaySeq;
    package.cashType = source.CashType;
    package.itemCode = static_cast<std::uint16_t>(_wtoi(source.InGamePackageID));
    package.giftable = source.GiftFlag == kGiftableFlag;
    package.name = source.PackageProductName;
    package.description = DescriptionLines(source.Description, source.PricUnitName);
    package.options = Options(system, source);
    return package;
}

ShopCategory MakeCategory(CInGameShopSystem& system, const CShopCategory& source)
{
    ShopCategory category;
    category.name = CategoryName(source.CategroyName);
    for (const int packageSeq : source.PackageList)
    {
        CShopPackage package;
        if (system.GetPackageList()->GetValueByKey(packageSeq, package))
            category.packages.push_back(MakePackage(system, package));
    }
    return category;
}

ShopZone MakeZone(CInGameShopSystem& system, const CShopCategory& source)
{
    ShopZone zone;
    zone.name = source.CategroyName;
    for (const int categorySeq : source.CategoryList)
    {
        CShopCategory scriptCategory;
        if (!system.GetCategoryList()->GetValueByKey(categorySeq, scriptCategory) ||
            scriptCategory.EventFlag == kEventCategoryFlag)
            continue;
        ShopCategory category = MakeCategory(system, scriptCategory);
        if (!category.packages.empty())
            zone.categories.push_back(std::move(category));
    }
    if (!zone.categories.empty())
        zone.cashType = zone.categories.front().packages.front().cashType;
    return zone;
}
} // namespace

ShopCatalog LoadShopCatalog(CInGameShopSystem& system)
{
    ShopCatalog catalog;
    if (system.GetCategoryList() == nullptr || system.GetPackageList() == nullptr)
        return catalog;
    CShopCategory category;
    for (int i = 0; system.GetCategoryList()->GetValueByIndex(i, category); ++i)
    {
        if (category.Root != kRootCategory)
            continue;
        ShopZone zone = MakeZone(system, category);
        if (!zone.categories.empty())
            catalog.push_back(std::move(zone));
    }
    return catalog;
}
} // namespace GameShop

#endif // KJH_ADD_INGAMESHOP_UI_SYSTEM
