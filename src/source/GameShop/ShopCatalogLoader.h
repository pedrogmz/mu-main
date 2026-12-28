#pragma once

#include "GameShop/ShopCatalog.h"

class CInGameShopSystem;

namespace GameShop
{
// The loaded script's catalog, in its order and the current language. Leaves out what has nothing to
// sell, and event categories, whose packages only the server knows. Empty while no script is loaded.
[[nodiscard]] ShopCatalog LoadShopCatalog(CInGameShopSystem& system);
} // namespace GameShop
