#pragma once

#include <RmlUi/Core/Types.h>

#include <vector>

namespace mu::ui::window
{
struct UnitedMarketPlaceRmlModel
{
    float textPx = 0.f;     // native normal text size in physical px (RmlNativeTextSize.h)
    float boldTextPx = 0.f; // native bold text size

    Rml::String title;
    // The description's seven slots, in order; a slot the current place has nothing to say in is
    // empty rather than absent, so the theme can keep placing the ones after it.
    std::vector<Rml::String> lines;
    Rml::String warpText;
    // CButton::Render(): the label centred on its native line height, 23 / 2 - h / 2 whole units
    // down (reference px), its line box in physical px.
    float labelLinePx = 0.f;
    bool warpLocked = false; // the Warp button after a click, or while a remaining time is set
    Rml::String exitTooltip;

    // The market of OpenMU (docs/market.md). A server without it leaves the original window.
    bool hasMarket = false;
    bool marketOpen = false; // false while it is closed for maintenance: its buttons are off
    std::vector<Rml::String> marketLines;
    Rml::String buyText;
    Rml::String sellText;
    Rml::String salesText;
    Rml::String incomeText; // what the account sold lately; empty without a sale
    Rml::String warpQuestion;
};
} // namespace mu::ui::window
