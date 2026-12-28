#include "GameShop/ShopCatalogSelection.h"

#include <utility>

namespace GameShop
{
namespace
{
template <typename Container> bool HasIndex(const Container& container, int index)
{
    return index >= 0 && index < static_cast<int>(container.size());
}
} // namespace

void ShopCatalogSelection::Load(ShopCatalog catalog)
{
    m_catalog = std::move(catalog);
    m_zone = 0;
    m_category = kAllCategories;
    ListPackages();
}

bool ShopCatalogSelection::SelectZone(int index)
{
    if (index == m_zone || !HasIndex(m_catalog, index))
        return false;
    m_zone = index;
    m_category = kAllCategories;
    ListPackages();
    return true;
}

bool ShopCatalogSelection::SelectCategory(int index)
{
    const ShopZone* zone = Zone();
    if (zone == nullptr || index == m_category)
        return false;
    if (index != kAllCategories && !HasIndex(zone->categories, index - 1))
        return false;
    m_category = index;
    ListPackages();
    return true;
}

bool ShopCatalogSelection::SelectPackage(int index)
{
    if (index == m_package || !HasIndex(m_packages, index))
        return false;
    m_package = index;
    m_option = 0;
    return true;
}

bool ShopCatalogSelection::SelectOption(int index)
{
    const ShopPackage* package = Package();
    if (package == nullptr || index == m_option || !HasIndex(package->options, index))
        return false;
    m_option = index;
    return true;
}

const ShopZone* ShopCatalogSelection::Zone() const
{
    return HasIndex(m_catalog, m_zone) ? &m_catalog[m_zone] : nullptr;
}

const ShopPackage* ShopCatalogSelection::Package() const
{
    return HasIndex(m_packages, m_package) ? m_packages[m_package] : nullptr;
}

const ShopOption* ShopCatalogSelection::Option() const
{
    const ShopPackage* package = Package();
    if (package == nullptr || !HasIndex(package->options, m_option))
        return nullptr;
    return &package->options[m_option];
}

void ShopCatalogSelection::ListPackages()
{
    m_packages.clear();
    m_package = 0;
    m_option = 0;
    const ShopZone* zone = Zone();
    if (zone == nullptr)
        return;
    for (int i = 0; i < static_cast<int>(zone->categories.size()); ++i)
    {
        if (m_category != kAllCategories && m_category != i + 1)
            continue;
        for (const ShopPackage& package : zone->categories[i].packages)
            m_packages.push_back(&package);
    }
}
} // namespace GameShop
