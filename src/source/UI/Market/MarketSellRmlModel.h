#pragma once

#include <RmlUi/Core/Types.h>

#include <vector>

namespace mu::ui::window
{
struct MarketSellRmlModel
{
    float textPx = 0.f;     // native normal text size in physical px (RmlNativeTextSize.h)
    float boldTextPx = 0.f; // native bold text size

    Rml::String title;
    Rml::String hint; // in place of the item
    bool hasItem = false;
    Rml::String itemName;
    Rml::String itemNameColor;
    std::vector<Rml::String> itemOptions;
    Rml::String priceLabel;
    Rml::String price; // what is typed
    Rml::String coinUnit;
    bool priceInvalid = false;
    Rml::String priceError;
    Rml::String durationLabel;
    Rml::String duration;
    Rml::String listingsLabel;
    Rml::String listings;
    bool hasCommission = false;
    Rml::String incomeLabel;
    Rml::String income;
    Rml::String sellText;
    bool canSell = false;
};
} // namespace mu::ui::window
