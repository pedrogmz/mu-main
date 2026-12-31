#include "stdafx.h"
#include "UI/Market/MarketItems.h"
#include "GameLogic/Items/ItemRarities.h"
#include "Render/Items/ScopedItemTint.h"

#include "Engine/Object/ZzzInventory.h"
#include "I18N/All.h"
#include "UI/Inventory/ItemMng.h"
#include "UI/Market/MarketText.h"
#include "UI/RmlBridge/RmlElementBox.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/Tooltip/LegacyTextListTooltip.h"

#include <RmlUi/Core/ElementDocument.h>

namespace UI::Market
{
namespace
{
constexpr const char* IconSelector = ".market-pic";
constexpr const char* TooltipSelector = ".market-tip";
constexpr const char* IconsImage = "market_icons";
constexpr const char* IndexAttribute = "data-index";
constexpr const wchar_t* OptionSeparator = L" \u00B7 ";

const char* ColorOf(int textColor)
{
    switch (textColor)
    {
    case TEXT_COLOR_BLUE:
        return "#80b3ff";
    case TEXT_COLOR_GRAY:
        return "#a0a0a0";
    case TEXT_COLOR_RED:
        return "#ff3319";
    case TEXT_COLOR_YELLOW:
        return "#ffcc19";
    case TEXT_COLOR_GREEN:
    case TEXT_COLOR_GREEN_BLUE:
        return "#8ce6a0";
    case TEXT_COLOR_PURPLE:
    case TEXT_COLOR_REDPURPLE:
    case TEXT_COLOR_VIOLET:
        return "#c58cff";
    case TEXT_COLOR_ORANGE:
        return "#e6974d";
    default:
        return "#e6e0d0";
    }
}

int IndexOf(const Rml::Element& element)
{
    return element.GetAttribute<int>(IndexAttribute, -1);
}

Rml::ElementList FindAll(Rml::ElementDocument* document, const char* selector)
{
    Rml::ElementList elements;
    if (document != nullptr)
    {
        document->QuerySelectorAll(elements, selector);
    }

    return elements;
}

std::wstring JoinedOptions(const ITEM& item)
{
    std::wstring result;
    for (const std::wstring& option : ItemOptions(item))
    {
        result += result.empty() ? option : OptionSeparator + option;
    }

    return result;
}

MarketRow CreateRow(int index, const GameLogic::Market::Listing& listing, const ITEM& item)
{
    MarketRow row;
    row.index = index;
    row.name = ItemName(item);
    row.nameColor = ItemNameColor(item);
    row.options = ForModel(JoinedOptions(item));
    row.seller = listing.sellerName;
    row.time = ForModel(TimeLeftText(listing.secondsLeft));
    row.price = ForModel(PriceText(listing.price));
    row.own = listing.own;
    return row;
}
} // namespace

void RegisterMarketRow(Rml::DataModelConstructor& constructor)
{
    auto row = constructor.RegisterStruct<MarketRow>();
    row.RegisterMember("index", &MarketRow::index);
    row.RegisterMember("name", &MarketRow::name);
    row.RegisterMember("name_color", &MarketRow::nameColor);
    row.RegisterMember("options", &MarketRow::options);
    row.RegisterMember("seller", &MarketRow::seller);
    row.RegisterMember("time", &MarketRow::time);
    row.RegisterMember("price", &MarketRow::price);
    row.RegisterMember("own", &MarketRow::own);
    constructor.RegisterArray<std::vector<MarketRow>>();
}

ITEM CreateItem(const std::vector<uint8_t>& itemData)
{
    ITEM item{};
    FillItemFromParameters(item, ParseItemData(itemData));
    return item;
}

Rml::String ItemName(const ITEM& item)
{
    return ForModel(DescribeItemTooltipName(item).text);
}

Rml::String ItemNameColor(const ITEM& item)
{
    return ColorOf(DescribeItemTooltipName(item).color);
}

std::vector<std::wstring> ItemOptions(const ITEM& item)
{
    ITEM copy = item; // the tooltip's builder takes it as changeable
    // A blue name is no option.
    const std::wstring name = DescribeItemTooltipName(item).text;
    std::vector<std::wstring> options;
    for (const ItemTooltipLine& line : BuildItemTooltipLines(&copy, false))
    {
        const bool isBlank = line.text.find_first_not_of(L" \n") == std::wstring::npos;
        if (line.color == TEXT_COLOR_BLUE && !isBlank && line.text != name)
        {
            options.push_back(line.text);
        }
    }

    return options;
}

void MarketItems::Assign(const std::vector<GameLogic::Market::Listing>& listings)
{
    HideTooltip();
    m_Items.clear();
    m_Rows.clear();
    for (const auto& listing : listings)
    {
        m_Items.push_back(CreateItem(listing.itemData));
        m_Rows.push_back(CreateRow(static_cast<int>(m_Rows.size()), listing, m_Items.back()));
    }
}

const ITEM* MarketItems::ItemAt(int index) const
{
    return index >= 0 && index < static_cast<int>(m_Items.size()) ? &m_Items[static_cast<size_t>(index)] : nullptr;
}

void MarketItems::SyncIcons(Rml::ElementDocument* document, bool visible)
{
    m_Document = document;
    m_Icons.Sync(document != nullptr ? document->GetElementById(IconsImage) : nullptr, visible && !m_Items.empty());
}

void MarketItems::DrawIcons()
{
    for (Rml::Element* box : FindAll(m_Document, IconSelector))
    {
        const ITEM* item = ItemAt(IndexOf(*box));
        Rml::Vector2f offset;
        Rml::Vector2f size;
        if (item != nullptr && UI::RmlBridge::DrawnBox(*box, Rml::BoxArea::Border, offset, size))
        {
            const Render::Items::ScopedItemTint tint(GameLogic::Items::ItemTintOf(*item));
            RenderItem3D(offset.x, offset.y, size.x, size.y, item->Type, item->Level, item->ExcellentFlags,
                         item->AncientDiscriminator, true);
        }
    }
}

void MarketItems::RenderTooltip(Rml::ElementDocument* document)
{
    for (Rml::Element* cell : FindAll(document, TooltipSelector))
    {
        const ITEM* item = ItemAt(IndexOf(*cell));
        Rml::Vector2f offset;
        Rml::Vector2f size;
        if (item != nullptr && UI::RmlBridge::IsPointerOver(cell) &&
            UI::RmlBridge::DrawnBox(*cell, Rml::BoxArea::Border, offset, size))
        {
            RenderItemInfoAtPx(offset.x + size.x / 2.f, offset.y + size.y, item, false);
            m_TooltipShown = true;
            return;
        }
    }

    HideTooltip();
}

void MarketItems::HideTooltip()
{
    if (m_TooltipShown)
    {
        UI::Tooltip::HideLegacyTextList();
        m_TooltipShown = false;
    }
}
} // namespace UI::Market
