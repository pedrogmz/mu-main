#pragma once

#include "UI/Market/MarketRow.h"

#include <vector>

namespace mu::ui::window
{
struct MarketShopRmlModel
{
    float textPx = 0.f;     // native normal text size in physical px (RmlNativeTextSize.h)
    float boldTextPx = 0.f; // native bold text size

    Rml::String title; // the seller's name
    Rml::String countText;
    std::vector<UI::Market::MarketRow> rows;
    Rml::String buyText;
    Rml::String ownText;
    Rml::String balance;
};
} // namespace mu::ui::window
