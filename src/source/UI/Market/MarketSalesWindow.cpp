#include "stdafx.h"
#include "UI/Market/MarketSalesWindow.h"

#include "Core/Utilities/StringUtils.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Market/MarketText.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "UI/RmlBridge/RmlWindowClose.h"

#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <utility>

using namespace mu::ui::window;
using UI::Market::ForModel;
using UI::Market::Format;
using UI::Market::PriceText;

namespace
{
namespace Market = GameLogic::Market;

std::wstring DetailText(const Market::HistoryEntry& entry)
{
    const std::wstring name = StringUtils::NarrowToWide(entry.otherName);
    switch (entry.kind)
    {
    case Market::HistoryKind::Sold:
        return Format(I18N::Game::MarketSoldTo, name.c_str());
    case Market::HistoryKind::Bought:
        return Format(I18N::Game::MarketBoughtFrom, name.c_str());
    case Market::HistoryKind::TakenBack:
        return I18N::Game::MarketTakenBack;
    case Market::HistoryKind::Expired:
        return I18N::Game::MarketTakenBackExpired;
    }

    return {};
}

std::wstring AmountText(const Market::HistoryEntry& entry)
{
    switch (entry.kind)
    {
    case Market::HistoryKind::Sold:
        return L"+" + PriceText(entry.price - std::min(entry.commission, entry.price));
    case Market::HistoryKind::Bought:
        return L"-" + PriceText(entry.price);
    default:
        return {};
    }
}

std::vector<MarketHistoryRow> HistoryRows(const std::vector<Market::HistoryEntry>& entries)
{
    std::vector<MarketHistoryRow> rows;
    for (const Market::HistoryEntry& entry : entries)
    {
        rows.push_back({entry.itemName, ForModel(DetailText(entry)), ForModel(UI::Market::TimestampText(entry.timestamp)),
                        ForModel(AmountText(entry)), entry.kind == Market::HistoryKind::Sold});
    }

    return rows;
}
} // namespace

CMarketSalesWindow::CMarketSalesWindow()
    : CMarketWindowBase(INTERFACE_MARKET_SALES),
      m_RmlView("market_sales",
                [this](Rml::DataModelConstructor& c, MarketSalesRmlModel& model) { BindRmlModel(c, model); },
                {{"Data/Interface/RmlUi/market_sales.rml"}})
{
}

CMarketSalesWindow::~CMarketSalesWindow()
{
    Release();
}

void CMarketSalesWindow::ReleaseDocument()
{
    m_RmlView.Release();
}

void CMarketSalesWindow::OpeningProcess()
{
    if (!g_pNewUISystem->IsVisible(INTERFACE_INVENTORY))
    {
        g_pNewUISystem->Show(INTERFACE_INVENTORY);
    }

    CMarketWindowBase::OpeningProcess();
}

void CMarketSalesWindow::ClosingProcess()
{
    m_PendingTakeBack = -1;
    m_PendingToggle = false;
    m_Items.HideTooltip();
    m_Items.SyncIcons(Document(), false);
    SyncField(m_RmlView.Binder(), &MarketSalesRmlModel::showsHistory, "shows_history", false);
}

bool CMarketSalesWindow::Render()
{
    m_Items.RenderTooltip(Document());
    return true;
}

void CMarketSalesWindow::BindRmlModel(Rml::DataModelConstructor& c, MarketSalesRmlModel& model)
{
    UI::RmlBridge::BindWindowClose(c, INTERFACE_MARKET_SALES);
    c.Bind("text_px", &model.textPx);
    c.Bind("bold_text_px", &model.boldTextPx);
    c.Bind("title", &model.title);
    c.Bind("shows_history", &model.showsHistory);
    c.Bind("for_sale_text", &model.forSaleText);
    c.Bind("to_collect_text", &model.toCollectText);
    c.Bind("empty_text", &model.emptyText);
    c.Bind("withdraw_text", &model.withdrawText);
    c.Bind("collect_text", &model.collectText);
    c.Bind("toggle_text", &model.toggleText);
    UI::Market::RegisterMarketRow(c);
    c.Bind("for_sale", &model.forSale);
    c.Bind("to_collect", &model.toCollect);

    auto row = c.RegisterStruct<MarketHistoryRow>();
    row.RegisterMember("item", &MarketHistoryRow::item);
    row.RegisterMember("detail", &MarketHistoryRow::detail);
    row.RegisterMember("time", &MarketHistoryRow::time);
    row.RegisterMember("amount", &MarketHistoryRow::amount);
    row.RegisterMember("income", &MarketHistoryRow::income);
    c.RegisterArray<std::vector<MarketHistoryRow>>();
    c.Bind("history", &model.history);

    c.BindEventCallback("market_take_back",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        { m_PendingTakeBack = arguments.empty() ? -1 : arguments[0].Get<int>(-1); });
    c.BindEventCallback("market_history",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { m_PendingToggle = true; });

    model.title = ForModel(I18N::Game::MarketMySales);
    model.withdrawText = ForModel(I18N::Game::MarketWithdraw);
    model.collectText = ForModel(I18N::Game::MarketCollect);
}

void CMarketSalesWindow::Request()
{
    SocketClient->ToGameServer()->SendMarketOwnListingsRequest();
    if (m_RmlView.GetModel().showsHistory)
    {
        SocketClient->ToGameServer()->SendMarketHistoryRequest();
    }
}

void CMarketSalesWindow::SyncContent()
{
    // The items come back into the inventory, so the window closes with it.
    if (!g_pNewUISystem->IsVisible(INTERFACE_INVENTORY))
    {
        Close();
        return;
    }

    UI::RmlBridge::SyncNativeTextSize(m_RmlView.Binder());
    SyncField(m_RmlView.Binder(), &MarketSalesRmlModel::boldTextPx, "bold_text_px",
              UI::RmlBridge::NativeTextPx(UI::Scaling::FontRole::Bold));
    SyncListings();
    SyncHistory();
    SyncTexts();
    m_Items.SyncIcons(Document(), !m_RmlView.GetModel().showsHistory);
}

void CMarketSalesWindow::SyncListings()
{
    const Market::Store& received = Market::Received();
    if (received.ownRevision == m_ShownRevision)
    {
        return;
    }

    m_ShownRevision = received.ownRevision;
    m_Items.Assign(received.own.entries);
    std::vector<UI::Market::MarketRow> forSale;
    std::vector<UI::Market::MarketRow> toCollect;
    for (const UI::Market::MarketRow& row : m_Items.Rows())
    {
        const bool isExpired = received.own.entries[static_cast<size_t>(row.index)].secondsLeft == 0;
        (isExpired ? toCollect : forSale).push_back(row);
    }

    SyncField(m_RmlView.Binder(), &MarketSalesRmlModel::forSale, "for_sale", std::move(forSale));
    SyncField(m_RmlView.Binder(), &MarketSalesRmlModel::toCollect, "to_collect", std::move(toCollect));
}

void CMarketSalesWindow::SyncHistory()
{
    const Market::Store& received = Market::Received();
    if (received.historyRevision != m_ShownHistory)
    {
        m_ShownHistory = received.historyRevision;
        SyncField(m_RmlView.Binder(), &MarketSalesRmlModel::history, "history", HistoryRows(received.history));
    }
}

void CMarketSalesWindow::SyncTexts()
{
    const MarketSalesRmlModel& model = m_RmlView.GetModel();
    const Market::State state = Market::Received().state.value_or(Market::State{});
    auto& binder = m_RmlView.Binder();
    SyncField(binder, &MarketSalesRmlModel::forSaleText, "for_sale_text",
              ForModel(Format(I18N::Game::MarketForSale, static_cast<int>(model.forSale.size()),
                              static_cast<int>(state.maximumListings))));
    SyncField(binder, &MarketSalesRmlModel::toCollectText, "to_collect_text",
              ForModel(Format(I18N::Game::MarketToCollect, static_cast<int>(model.toCollect.size()))));
    SyncField(binder, &MarketSalesRmlModel::toggleText, "toggle_text",
              ForModel(model.showsHistory ? I18N::Game::MarketViewSales : I18N::Game::MarketViewHistory));

    const bool isEmpty = model.showsHistory ? model.history.empty() : m_Items.Rows().empty();
    const wchar_t* emptyText = model.showsHistory ? I18N::Game::MarketNoHistory : I18N::Game::MarketNoSales;
    SyncField(binder, &MarketSalesRmlModel::emptyText, "empty_text", isEmpty ? ForModel(emptyText) : Rml::String());
}

void CMarketSalesWindow::HandleActions()
{
    const int index = std::exchange(m_PendingTakeBack, -1);
    if (m_Items.ItemAt(index) != nullptr)
    {
        const auto& entry = Market::Received().own.entries[static_cast<size_t>(index)];
        SocketClient->ToGameServer()->SendMarketTakeBackRequest(entry.id);
    }

    if (std::exchange(m_PendingToggle, false))
    {
        SyncField(m_RmlView.Binder(), &MarketSalesRmlModel::showsHistory, "shows_history",
                  !m_RmlView.GetModel().showsHistory);
        Request();
    }
}
