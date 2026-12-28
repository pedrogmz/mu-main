#pragma once

#include "GameLogic/Market/Market.h"

namespace UI::Market
{
// Asks the player before the item of the listing is bought, and sends the purchase. `windowId` is the
// window it was clicked in: the question goes away with it.
void ConfirmPurchase(const GameLogic::Market::Listing& listing, const ITEM& item, DWORD windowId);
// "You have 1,200 KC".
std::wstring BalanceText();
} // namespace UI::Market
