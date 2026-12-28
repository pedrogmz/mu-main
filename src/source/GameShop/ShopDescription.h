#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace GameShop
{
// A package's description as the lines to show: without the script's bullets ("-", "*") and
// without its lines that repeat the prices ("7Day - 500 Kryon Coin"), which the options show.
// `priceUnit` is the coin's name in the script.
[[nodiscard]] std::vector<std::wstring> DescriptionLines(std::wstring_view description, std::wstring_view priceUnit);
} // namespace GameShop
