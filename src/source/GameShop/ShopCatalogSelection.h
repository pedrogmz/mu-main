#pragma once

#include "GameShop/ShopCatalog.h"

#include <vector>

namespace GameShop
{
// What the player has picked in the catalog: a coin's zone, one of its categories or all of them,
// a package and one of its options. Choosing one level starts the levels under it at their first.
class ShopCatalogSelection
{
public:
    // The category index that lists the whole zone; the zone's own categories follow it.
    static constexpr int kAllCategories = 0;

    ShopCatalogSelection() = default;
    ShopCatalogSelection(const ShopCatalogSelection&) = delete;
    ShopCatalogSelection& operator=(const ShopCatalogSelection&) = delete;

    void Load(ShopCatalog catalog);

    // Each returns whether the selection changed.
    bool SelectZone(int index);
    bool SelectCategory(int index);
    bool SelectPackage(int index);
    bool SelectOption(int index);

    const ShopCatalog& Catalog() const
    {
        return m_catalog;
    }
    // The packages of the picked category, in the script's order.
    const std::vector<const ShopPackage*>& Packages() const
    {
        return m_packages;
    }

    int ZoneIndex() const
    {
        return m_zone;
    }
    int CategoryIndex() const
    {
        return m_category;
    }
    int PackageIndex() const
    {
        return m_package;
    }
    int OptionIndex() const
    {
        return m_option;
    }

    // Null when the catalog has nothing to pick.
    const ShopZone* Zone() const;
    const ShopPackage* Package() const;
    const ShopOption* Option() const;

private:
    void ListPackages();

    ShopCatalog m_catalog;
    std::vector<const ShopPackage*> m_packages;
    int m_zone = 0;
    int m_category = kAllCategories;
    int m_package = 0;
    int m_option = 0;
};
} // namespace GameShop
