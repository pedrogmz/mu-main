#include "stdafx.h"
#include "UI/Market/MarketConversation.h"

#include "GameLogic/Market/Market.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Market/MarketText.h"

#include <algorithm>
#include <iterator>

namespace UI::Market
{
namespace
{
constexpr DWORD Windows[] = {
    mu::ui::window::INTERFACE_UNITEDMARKETPLACE_NPC_JULIA,
    mu::ui::window::INTERFACE_MARKET,
    mu::ui::window::INTERFACE_MARKET_SHOP,
    mu::ui::window::INTERFACE_MARKET_SELL,
    mu::ui::window::INTERFACE_MARKET_SALES,
};

void ShowResults()
{
    auto& results = GameLogic::Market::Received().results;
    for (const auto& result : results)
    {
        ShowMessage(ActionResultText(result), result.result != GameLogic::Market::ResultCode::Success);
    }

    results.clear();
}
} // namespace

void MarketConversation::Update()
{
    ShowResults();
    const bool isOpen = std::any_of(std::begin(Windows), std::end(Windows),
                                    [](DWORD window) { return g_pNewUISystem->IsVisible(window); });
    if (!m_Active || isOpen)
    {
        return;
    }

    m_Active = false;
    SocketClient->ToGameServer()->SendCloseNpcRequest();
}
} // namespace UI::Market
