#pragma once

#include "UI/Market/MarketRow.h"

#include <vector>

namespace mu::ui::window
{
// One transaction of the account.
struct MarketHistoryRow
{
    Rml::String item;
    Rml::String detail; // what happened, and with whom
    Rml::String time;
    Rml::String amount; // the coins it brought or cost; empty without any
    bool income = false;

    bool operator==(const MarketHistoryRow&) const = default;
};

struct MarketSalesRmlModel
{
    float textPx = 0.f;     // native normal text size in physical px (RmlNativeTextSize.h)
    float boldTextPx = 0.f; // native bold text size

    Rml::String title;
    bool showsHistory = false;
    Rml::String forSaleText;
    std::vector<UI::Market::MarketRow> forSale;
    Rml::String toCollectText;
    std::vector<UI::Market::MarketRow> toCollect;
    std::vector<MarketHistoryRow> history;
    Rml::String emptyText;
    Rml::String withdrawText;
    Rml::String collectText;
    Rml::String toggleText;
};
} // namespace mu::ui::window
