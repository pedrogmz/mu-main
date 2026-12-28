#pragma once

#include "UI/Market/MarketItems.h"
#include "UI/Market/MarketRmlModel.h"
#include "UI/Market/MarketWindowBase.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <cstdint>

namespace mu::ui::window
{
// Every item of the market, to search and to buy (market.rml). Julia's "Buy" opens it; the name of a
// seller opens their items (CMarketShopWindow).
class CMarketWindow : public CMarketWindowBase
{
public:
    CMarketWindow();
    ~CMarketWindow() override;

    bool Render() override;
    void ClosingProcess() override;

private:
    // What a click asks for; handled in Update().
    enum class Action
    {
        None,
        Category,
        Order,
        ToggleFilters,
        Option,
        Level,
        PreviousPage,
        NextPage,
        Buy,
        OpenSeller,
    };

    Rml::ElementDocument* Document() const override
    {
        return m_RmlView.Document();
    }
    void BuildDocument() override
    {
        m_RmlView.Ensure();
    }
    void ReleaseDocument() override;
    void Request() override;
    void SyncContent() override;
    void HandleActions() override;

    void BindRmlModel(Rml::DataModelConstructor& c, MarketRmlModel& model);
    void SyncSearchText();
    void SyncFilters();
    void SyncListings();
    void SyncPages();
    // Changes the search and asks for its first page.
    void SearchAgain();
    void ChangeSearch(Action action, int index);
    void ShowPage(int page);

    GameLogic::Market::Search m_Search;
    uint8_t m_Token = 0;
    unsigned long long m_SearchTextAt = 0; // when the typed text is searched; 0: nothing was typed
    uint32_t m_ShownRevision = 0;
    Action m_PendingAction = Action::None;
    int m_PendingIndex = -1;
    UI::Market::MarketItems m_Items;
    UI::RmlBridge::ThemedView<MarketRmlModel> m_RmlView;
};
} // namespace mu::ui::window
