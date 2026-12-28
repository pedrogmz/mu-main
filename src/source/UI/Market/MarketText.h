#pragma once

#include "GameLogic/Market/Market.h"

#include <RmlUi/Core/Types.h>

#include <cstdint>
#include <string>

// The texts of the market's windows, in the player's language.
namespace UI::Market
{
// "1,200 KC".
std::wstring PriceText(uint32_t price);
// "KC", the unit of PriceText().
std::wstring CoinUnit();
// "12 d", "5 h", "40 min", or that it is expired.
std::wstring TimeLeftText(uint32_t secondsLeft);
// "26/12 18:40" in the player's time zone.
std::wstring TimestampText(uint32_t secondsSince1970);
// The message the player gets about what the server did.
std::wstring ActionResultText(const GameLogic::Market::ActionResult& result);
// Writes a message into the system log.
void ShowMessage(const std::wstring& text, bool isError);

// Formats a text of the resources with its arguments, for the data model.
std::wstring Format(const wchar_t* format, ...);
Rml::String ForModel(const std::wstring& text);
} // namespace UI::Market
