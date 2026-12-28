#pragma once

#include "GameLogic/Market/Market.h"
#include "UI/Inventory/ItemCameraTarget.h"
#include "UI/Market/MarketRow.h"

#include <vector>

namespace Rml
{
class Element;
class ElementDocument;
} // namespace Rml

namespace UI::Market
{
// The items of the listings a window shows: their names and options for the rows, their live icons and
// the tooltip of the one under the pointer.
//
// The markup gives every icon's box the class "market-pic" and the attribute data-index, and one image
// "market_icons" over the boxes, which shows them all.
class MarketItems
{
public:
    void Assign(const std::vector<GameLogic::Market::Listing>& listings);

    const std::vector<MarketRow>& Rows() const
    {
        return m_Rows;
    }
    // Null for an index without a listing.
    const ITEM* ItemAt(int index) const;

    // Once a frame.
    void SyncIcons(Rml::ElementDocument* document, bool visible);
    // From the window's Render(): the tooltip of the item whose icon or name is under the pointer.
    void RenderTooltip(Rml::ElementDocument* document);
    // When the window hides.
    void HideTooltip();

private:
    void DrawIcons();

    std::vector<ITEM> m_Items;
    std::vector<MarketRow> m_Rows;
    Rml::ElementDocument* m_Document = nullptr;
    bool m_TooltipShown = false;
    UI::Items::ItemCameraTarget m_Icons{[this](const Rml::Vector2f&, const Rml::Vector2f&) { DrawIcons(); }};
};

// The item of a listing, as the inventory would hold it.
ITEM CreateItem(const std::vector<uint8_t>& itemData);
// An item's name and the color its tooltip gives it.
Rml::String ItemName(const ITEM& item);
Rml::String ItemNameColor(const ITEM& item);
// The options of an item, one per entry, as its tooltip writes them.
std::vector<std::wstring> ItemOptions(const ITEM& item);
} // namespace UI::Market
