#include "stdafx.h"
#include "UI/Market/MarketWindow.h"

#include "Core/Utilities/StringUtils.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Market/MarketPurchase.h"
#include "UI/Market/MarketShopWindow.h"
#include "UI/Market/MarketText.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "UI/RmlBridge/RmlWindowClose.h"

#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <iterator>
#include <utility>

using namespace mu::ui::window;
using UI::Market::Format;
using UI::Market::ForModel;

namespace
{
namespace Market = GameLogic::Market;

// How long the player may pause while typing before the text is searched.
constexpr unsigned long long SearchDelayMs = 400;
constexpr int OrderCount = 3;
constexpr uint8_t MinimumLevels[] = {0, 7, 9, 11, 13, 15};
constexpr uint8_t Options[] = {Market::OptionLuck, Market::OptionSkill, Market::OptionExcellent, Market::OptionAncient,
                               Market::OptionSockets};

const wchar_t* OrderText(Market::Order order)
{
    switch (order)
    {
    case Market::Order::PriceAscending:
        return I18N::Game::MarketCheapest;
    case Market::Order::PriceDescending:
        return I18N::Game::MarketMostExpensive;
    default:
        return I18N::Game::MarketNewest;
    }
}

uint8_t NextLevel(uint8_t level)
{
    const auto* next = std::upper_bound(std::begin(MinimumLevels), std::end(MinimumLevels), level);
    return next != std::end(MinimumLevels) ? *next : MinimumLevels[0];
}

std::vector<MarketChoice> CategoryChoices(Market::Category selected)
{
    const wchar_t* const texts[] = {I18N::Game::MarketAll,   I18N::Game::MarketWeapons, I18N::Game::MarketArmor,
                                    I18N::Game::MarketWings, I18N::Game::MarketJewels,  I18N::Game::MarketOthers};
    std::vector<MarketChoice> choices;
    for (const wchar_t* text : texts)
    {
        const int index = static_cast<int>(choices.size());
        choices.push_back({index, ForModel(text), index == static_cast<int>(selected)});
    }

    return choices;
}

std::vector<MarketChoice> OptionChoices(uint8_t required)
{
    const wchar_t* const texts[] = {I18N::Game::MarketLuck, I18N::Game::MarketSkill, I18N::Game::MarketExcellent,
                                    I18N::Game::MarketAncient, I18N::Game::MarketSockets};
    std::vector<MarketChoice> choices;
    for (const wchar_t* text : texts)
    {
        const size_t index = choices.size();
        choices.push_back({static_cast<int>(index), ForModel(text), (required & Options[index]) != 0});
    }

    return choices;
}

std::wstring EmptyText()
{
    const auto& state = Market::Received().state;
    return state && !state->available ? I18N::Game::MarketMaintenance : I18N::Game::MarketNothingFound;
}
} // namespace

CMarketWindow::CMarketWindow()
    : CMarketWindowBase(INTERFACE_MARKET),
      m_RmlView("market", [this](Rml::DataModelConstructor& c, MarketRmlModel& model) { BindRmlModel(c, model); },
                {{"Data/Interface/RmlUi/market.rml"}})
{
}

CMarketWindow::~CMarketWindow()
{
    Release();
}

void CMarketWindow::ReleaseDocument()
{
    m_RmlView.Release();
}

bool CMarketWindow::Render()
{
    m_Items.RenderTooltip(Document());
    return true;
}

void CMarketWindow::ClosingProcess()
{
    m_PendingAction = Action::None;
    m_Items.HideTooltip();
    m_Items.SyncIcons(Document(), false);
}

void CMarketWindow::BindRmlModel(Rml::DataModelConstructor& c, MarketRmlModel& model)
{
    UI::RmlBridge::BindWindowClose(c, INTERFACE_MARKET);
    c.Bind("text_px", &model.textPx);
    c.Bind("bold_text_px", &model.boldTextPx);
    c.Bind("title", &model.title);
    c.Bind("search_text", &model.searchText);
    c.Bind("search_hint", &model.searchHint);
    c.Bind("order_text", &model.orderText);
    c.Bind("filters_text", &model.filtersText);
    c.Bind("filters_open", &model.filtersOpen);
    c.Bind("level_text", &model.levelText);
    c.Bind("item_column", &model.itemColumn);
    c.Bind("seller_column", &model.sellerColumn);
    c.Bind("time_column", &model.timeColumn);
    c.Bind("price_column", &model.priceColumn);
    c.Bind("empty_text", &model.emptyText);
    c.Bind("buy_text", &model.buyText);
    c.Bind("own_text", &model.ownText);
    c.Bind("balance", &model.balance);
    c.Bind("page_text", &model.pageText);
    c.Bind("has_previous", &model.hasPrevious);
    c.Bind("has_next", &model.hasNext);

    auto choice = c.RegisterStruct<MarketChoice>();
    choice.RegisterMember("index", &MarketChoice::index);
    choice.RegisterMember("text", &MarketChoice::text);
    choice.RegisterMember("on", &MarketChoice::on);
    c.RegisterArray<std::vector<MarketChoice>>();
    c.Bind("categories", &model.categories);
    c.Bind("options", &model.options);
    UI::Market::RegisterMarketRow(c);
    c.Bind("rows", &model.rows);

    const auto queue = [this](Action action)
    {
        return [this, action](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
        {
            m_PendingAction = action;
            m_PendingIndex = arguments.empty() ? -1 : arguments[0].Get<int>(-1);
        };
    };
    c.BindEventCallback("market_category", queue(Action::Category));
    c.BindEventCallback("market_order", queue(Action::Order));
    c.BindEventCallback("market_filters", queue(Action::ToggleFilters));
    c.BindEventCallback("market_option", queue(Action::Option));
    c.BindEventCallback("market_level", queue(Action::Level));
    c.BindEventCallback("market_previous", queue(Action::PreviousPage));
    c.BindEventCallback("market_next", queue(Action::NextPage));
    c.BindEventCallback("market_buy", queue(Action::Buy));
    c.BindEventCallback("market_seller", queue(Action::OpenSeller));

    model.title = ForModel(I18N::Game::MarketTitle);
    model.searchHint = ForModel(I18N::Game::MarketSearchHint);
    model.filtersText = ForModel(I18N::Game::MarketMoreFilters);
    model.itemColumn = ForModel(I18N::Game::MarketItem);
    model.sellerColumn = ForModel(I18N::Game::MarketSeller);
    model.timeColumn = ForModel(I18N::Game::MarketExpires);
    model.priceColumn = ForModel(I18N::Game::MarketPriceColumn);
    model.buyText = ForModel(I18N::Game::MarketBuy);
    model.ownText = ForModel(I18N::Game::MarketYours);
}

void CMarketWindow::Request()
{
    ++m_Token;
    SocketClient->ToGameServer()->SendMarketSearchRequest(m_Search, m_Token);
}

void CMarketWindow::SyncContent()
{
    UI::RmlBridge::SyncNativeTextSize(m_RmlView.Binder());
    SyncField(m_RmlView.Binder(), &MarketRmlModel::boldTextPx, "bold_text_px",
              UI::RmlBridge::NativeTextPx(UI::Scaling::FontRole::Bold));
    SyncField(m_RmlView.Binder(), &MarketRmlModel::balance, "balance", ForModel(UI::Market::BalanceText()));
    SyncSearchText();
    SyncFilters();
    SyncListings();
    m_Items.SyncIcons(Document(), IsVisible());
}

void CMarketWindow::SyncSearchText()
{
    const std::string& typed = m_RmlView.GetModel().searchText;
    if (typed == m_Search.text)
    {
        m_SearchTextAt = 0;
        return;
    }

    const unsigned long long now = GetTickCount64();
    if (m_SearchTextAt == 0)
    {
        m_SearchTextAt = now + SearchDelayMs;
    }
    else if (now >= m_SearchTextAt)
    {
        m_SearchTextAt = 0;
        m_Search.text = typed;
        SearchAgain();
    }
}

void CMarketWindow::SyncFilters()
{
    auto& binder = m_RmlView.Binder();
    SyncField(binder, &MarketRmlModel::orderText, "order_text", ForModel(OrderText(m_Search.order)));
    SyncField(binder, &MarketRmlModel::categories, "categories", CategoryChoices(m_Search.category));
    SyncField(binder, &MarketRmlModel::options, "options", OptionChoices(m_Search.requiredOptions));
    SyncField(binder, &MarketRmlModel::levelText, "level_text",
              ForModel(m_Search.minimumLevel == 0
                           ? std::wstring(I18N::Game::MarketAnyLevel)
                           : Format(I18N::Game::MarketMinimumLevel, static_cast<int>(m_Search.minimumLevel))));
}

void CMarketWindow::SyncListings()
{
    const Market::Store& received = Market::Received();
    // An answer to an earlier search is out of date.
    if (received.searchRevision == m_ShownRevision || received.search.token != m_Token)
    {
        return;
    }

    m_ShownRevision = received.searchRevision;
    // The server gives the last page when the asked one doesn't exist anymore.
    m_Search.page = received.search.page;
    m_Items.Assign(received.search.entries);
    SyncField(m_RmlView.Binder(), &MarketRmlModel::rows, "rows", std::vector(m_Items.Rows()));
    SyncField(m_RmlView.Binder(), &MarketRmlModel::emptyText, "empty_text",
              m_Items.Rows().empty() ? ForModel(EmptyText()) : Rml::String());
    SyncPages();
}

void CMarketWindow::SyncPages()
{
    const Market::Listings& search = Market::Received().search;
    const int pageCount = std::max<int>(search.pageCount, 1);
    auto& binder = m_RmlView.Binder();
    SyncField(binder, &MarketRmlModel::pageText, "page_text",
              ForModel(Format(I18N::Game::MarketPage, search.page + 1, pageCount)));
    SyncField(binder, &MarketRmlModel::hasPrevious, "has_previous", search.page > 0);
    SyncField(binder, &MarketRmlModel::hasNext, "has_next", search.page + 1 < pageCount);
}

void CMarketWindow::SearchAgain()
{
    m_Search.page = 0;
    Request();
}

void CMarketWindow::ShowPage(int page)
{
    if (page < 0 || page >= Market::Received().search.pageCount)
    {
        return;
    }

    m_Search.page = static_cast<uint16_t>(page);
    Request();
}

void CMarketWindow::ChangeSearch(Action action, int index)
{
    if (action == Action::Category && index >= 0 && index <= static_cast<int>(Market::Category::Others))
    {
        m_Search.category = static_cast<Market::Category>(index);
    }
    else if (action == Action::Option && index >= 0 && index < static_cast<int>(std::size(Options)))
    {
        m_Search.requiredOptions ^= Options[index];
    }
    else if (action == Action::Order)
    {
        m_Search.order = static_cast<Market::Order>((static_cast<int>(m_Search.order) + 1) % OrderCount);
    }
    else if (action == Action::Level)
    {
        m_Search.minimumLevel = NextLevel(m_Search.minimumLevel);
    }

    SearchAgain();
}

void CMarketWindow::HandleActions()
{
    const Action action = std::exchange(m_PendingAction, Action::None);
    const auto& entries = Market::Received().search.entries;
    const ITEM* item = m_Items.ItemAt(m_PendingIndex);
    // The shown rows are the received ones, unless an answer to an earlier search came in between.
    const bool hasListing = item != nullptr && m_ShownRevision == Market::Received().searchRevision;

    switch (action)
    {
    case Action::None:
        return;
    case Action::Category:
    case Action::Order:
    case Action::Option:
    case Action::Level:
        ChangeSearch(action, m_PendingIndex);
        return;
    case Action::ToggleFilters:
        SyncField(m_RmlView.Binder(), &MarketRmlModel::filtersOpen, "filters_open", !m_RmlView.GetModel().filtersOpen);
        return;
    case Action::PreviousPage:
        ShowPage(m_Search.page - 1);
        return;
    case Action::NextPage:
        ShowPage(m_Search.page + 1);
        return;
    case Action::Buy:
        if (hasListing)
        {
            UI::Market::ConfirmPurchase(entries[static_cast<size_t>(m_PendingIndex)], *item, INTERFACE_MARKET);
        }
        return;
    case Action::OpenSeller:
        if (hasListing)
        {
            g_pMarketShopWindow->Open(entries[static_cast<size_t>(m_PendingIndex)].sellerName);
        }
        return;
    }
}
