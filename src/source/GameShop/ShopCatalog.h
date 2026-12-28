#pragma once

#include <cstdint>
#include <string>
#include <vector>

// The cash shop's script as plain data: every coin's categories with all of their packages, ready
// to show and to buy. Built by LoadShopCatalog() (ShopCatalogLoader.h).
namespace GameShop
{
// One way to buy a package: a duration, a quantity or a rate, and its price.
struct ShopOption
{
    // 0 for a package with one price, as the server expects.
    int priceSeq = 0;
    std::uint16_t itemCode = 0;
    int price = 0;
    std::wstring label;
    // How long the item lasts, or "-".
    std::wstring period;
};

struct ShopPackage
{
    int packageSeq = 0;
    int displaySeq = 0;
    int cashType = 0;
    std::uint16_t itemCode = 0;
    bool giftable = false;
    std::wstring name;
    std::vector<std::wstring> description;
    // Never empty.
    std::vector<ShopOption> options;
};

struct ShopCategory
{
    std::wstring name;
    std::vector<ShopPackage> packages;
};

// The packages sold for one coin.
struct ShopZone
{
    std::wstring name;
    int cashType = 0;
    std::vector<ShopCategory> categories;
};

using ShopCatalog = std::vector<ShopZone>;
} // namespace GameShop
