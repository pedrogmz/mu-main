#include "stdafx.h"
#include "UI/Market/MarketPurchase.h"

#include "Engine/Object/ZzzInventory.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Dialogs/GenericConfirmDialog.h"
#include "UI/Market/MarketText.h"

#include <utility>

namespace UI::Market
{
void ConfirmPurchase(const GameLogic::Market::Listing& listing, const ITEM& item, DWORD windowId)
{
    const auto& state = GameLogic::Market::Received().state;
    if (state && state->coins < listing.price)
    {
        ShowMessage(I18N::Game::MarketErrorCoins, true);
        return;
    }

    mu::ui::window::GenericDialogConfig config;
    config.showCancel = true;
    config.primaryLabel = I18N::Game::MarketBuy;
    config.cancelLabel = I18N::Game::Cancel;
    config.item3D = item;
    config.lines = {{DescribeItemTooltipName(item).text, true},
                    {Format(I18N::Game::MarketConfirmPurchase, PriceText(listing.price).c_str()), false}};
    config.isValid = [windowId] { return g_pNewUISystem->IsVisible(windowId); };
    config.onPrimary = [id = listing.id] { SocketClient->ToGameServer()->SendMarketBuyRequest(id); };
    mu::ui::window::g_pGenericConfirmDialog->Show(std::move(config));
}

std::wstring BalanceText()
{
    const auto& state = GameLogic::Market::Received().state;
    return Format(I18N::Game::MarketYouHave, PriceText(state ? state->coins : 0).c_str());
}
} // namespace UI::Market
