#include "stdafx.h"
#include "UI/Market/MarketShopWindow.h"

#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Market/MarketPurchase.h"
#include "UI/Market/MarketText.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "UI/RmlBridge/RmlWindowClose.h"

#include <RmlUi/Core/ElementDocument.h>

#include <utility>

using namespace mu::ui::window;
using UI::Market::Format;
using UI::Market::ForModel;

namespace
{
namespace Market = GameLogic::Market;
}

CMarketShopWindow::CMarketShopWindow()
    : CMarketWindowBase(INTERFACE_MARKET_SHOP),
      m_RmlView("market_shop", [this](Rml::DataModelConstructor& c, MarketShopRmlModel& model)
                { BindRmlModel(c, model); }, {{"Data/Interface/RmlUi/market_shop.rml"}})
{
}

CMarketShopWindow::~CMarketShopWindow()
{
    Release();
}

void CMarketShopWindow::ReleaseDocument()
{
    m_RmlView.Release();
}

void CMarketShopWindow::Open(const std::string& sellerName)
{
    m_StallKey.reset();
    ShowSeller(sellerName);
}

void CMarketShopWindow::OpenStall(uint16_t stallKey, const wchar_t* sellerName)
{
    m_StallKey = stallKey;
    ShowSeller(ForModel(sellerName));
}

void CMarketShopWindow::ShowSeller(std::string sellerName)
{
    m_SellerName = std::move(sellerName);
    // The items of the seller shown before are no answer for this one.
    Market::Received().seller = {};
    ++Market::Received().sellerRevision;
    g_pNewUISystem->Show(INTERFACE_MARKET_SHOP);
}

void CMarketShopWindow::Close()
{
    if (m_StallKey)
    {
        CMarketWindowBase::Close();
        return;
    }

    g_pNewUISystem->Show(INTERFACE_MARKET);
}

bool CMarketShopWindow::Render()
{
    m_Items.RenderTooltip(Document());
    return true;
}

void CMarketShopWindow::ClosingProcess()
{
    m_PendingPurchase = -1;
    m_PendingClose = false;
    m_Items.HideTooltip();
    m_Items.SyncIcons(Document(), false);
}

void CMarketShopWindow::BindRmlModel(Rml::DataModelConstructor& c, MarketShopRmlModel& model)
{
    UI::RmlBridge::BindWindowClose(c, [this] { m_PendingClose = true; });
    c.Bind("text_px", &model.textPx);
    c.Bind("bold_text_px", &model.boldTextPx);
    c.Bind("title", &model.title);
    c.Bind("count_text", &model.countText);
    c.Bind("buy_text", &model.buyText);
    c.Bind("own_text", &model.ownText);
    c.Bind("balance", &model.balance);
    UI::Market::RegisterMarketRow(c);
    c.Bind("rows", &model.rows);
    c.BindEventCallback("market_buy", [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        { m_PendingPurchase = arguments.empty() ? -1 : arguments[0].Get<int>(-1); });

    model.buyText = ForModel(I18N::Game::MarketBuy);
    model.ownText = ForModel(I18N::Game::MarketYours);
}

void CMarketShopWindow::Request()
{
    if (m_StallKey)
    {
        SocketClient->ToGameServer()->SendMarketStallRequest(*m_StallKey);
        return;
    }

    SocketClient->ToGameServer()->SendMarketSellerRequest(m_SellerName);
}

void CMarketShopWindow::SyncContent()
{
    auto& binder = m_RmlView.Binder();
    UI::RmlBridge::SyncNativeTextSize(binder);
    SyncField(binder, &MarketShopRmlModel::boldTextPx, "bold_text_px",
              UI::RmlBridge::NativeTextPx(UI::Scaling::FontRole::Bold));
    SyncField(binder, &MarketShopRmlModel::title, "title", Rml::String(m_SellerName));
    SyncField(binder, &MarketShopRmlModel::balance, "balance", ForModel(UI::Market::BalanceText()));
    SyncListings();
    m_Items.SyncIcons(Document(), IsVisible());
}

void CMarketShopWindow::SyncListings()
{
    const Market::Store& received = Market::Received();
    if (received.sellerRevision == m_ShownRevision)
    {
        return;
    }

    m_ShownRevision = received.sellerRevision;
    m_Items.Assign(received.seller.entries);
    auto& binder = m_RmlView.Binder();
    SyncField(binder, &MarketShopRmlModel::rows, "rows", std::vector(m_Items.Rows()));
    SyncField(binder, &MarketShopRmlModel::countText, "count_text",
              ForModel(Format(I18N::Game::MarketItemsForSale, static_cast<int>(m_Items.Rows().size()))));
}

void CMarketShopWindow::HandleActions()
{
    const int index = std::exchange(m_PendingPurchase, -1);
    if (const ITEM* item = m_Items.ItemAt(index); item != nullptr)
    {
        UI::Market::ConfirmPurchase(Market::Received().seller.entries[static_cast<size_t>(index)], *item,
                                    INTERFACE_MARKET_SHOP);
    }

    if (std::exchange(m_PendingClose, false))
    {
        Close();
    }
}
