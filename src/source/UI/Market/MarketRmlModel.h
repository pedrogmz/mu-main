#pragma once

#include "UI/Market/MarketRow.h"

#include <vector>

namespace mu::ui::window
{
// A tab or a filter which can be on.
struct MarketChoice
{
    int index = 0;
    Rml::String text;
    bool on = false;

    bool operator==(const MarketChoice&) const = default;
};

struct MarketRmlModel
{
    float textPx = 0.f;     // native normal text size in physical px (RmlNativeTextSize.h)
    float boldTextPx = 0.f; // native bold text size

    Rml::String title;
    Rml::String searchText;
    Rml::String searchHint;
    Rml::String orderText;
    Rml::String filtersText;
    bool filtersOpen = false;
    std::vector<MarketChoice> categories;
    std::vector<MarketChoice> options;
    Rml::String levelText;
    Rml::String itemColumn;
    Rml::String sellerColumn;
    Rml::String timeColumn;
    Rml::String priceColumn;
    std::vector<UI::Market::MarketRow> rows;
    Rml::String emptyText; // in place of the rows
    Rml::String buyText;
    Rml::String ownText;
    Rml::String balance;
    Rml::String pageText;
    bool hasPrevious = false;
    bool hasNext = false;
};
} // namespace mu::ui::window
