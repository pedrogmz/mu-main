#pragma once

#include <RmlUi/Core/DataModelHandle.h>
#include <RmlUi/Core/Types.h>

#include <vector>

namespace UI::Market
{
// One listing as a window shows it.
struct MarketRow
{
    int index = 0; // into the received listings, which the buttons name
    Rml::String name;
    Rml::String nameColor;
    Rml::String options;
    Rml::String seller;
    Rml::String time;
    Rml::String price;
    bool own = false;

    bool operator==(const MarketRow&) const = default;
};

// Lets a data model show a std::vector<MarketRow>.
void RegisterMarketRow(Rml::DataModelConstructor& constructor);
} // namespace UI::Market
