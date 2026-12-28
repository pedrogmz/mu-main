#include "GameShop/ShopDescription.h"

namespace GameShop
{
namespace
{
constexpr wchar_t kLineBreak = L'#';
constexpr std::wstring_view kBullets = L"-* ";

std::wstring_view WithoutBullet(std::wstring_view line)
{
    const std::size_t start = line.find_first_not_of(kBullets);
    if (start == std::wstring_view::npos)
        return {};
    return line.substr(start, line.find_last_not_of(L' ') + 1 - start);
}

// "500 Kryon Coin - 7Day" or "7Day - 500 Kryon Coin".
bool IsPrice(std::wstring_view line, std::wstring_view priceUnit)
{
    const bool startsWithNumber = line.front() >= L'0' && line.front() <= L'9';
    return startsWithNumber && !priceUnit.empty() && line.find(L" - ") != std::wstring_view::npos &&
           line.find(priceUnit) != std::wstring_view::npos;
}
} // namespace

std::vector<std::wstring> DescriptionLines(std::wstring_view description, std::wstring_view priceUnit)
{
    std::vector<std::wstring> lines;
    while (!description.empty())
    {
        const std::size_t end = description.find(kLineBreak);
        const std::wstring_view line = WithoutBullet(description.substr(0, end));
        if (!line.empty() && !IsPrice(line, priceUnit))
            lines.emplace_back(line);
        if (end == std::wstring_view::npos)
            break;
        description.remove_prefix(end + 1);
    }
    return lines;
}
} // namespace GameShop
