#pragma once

#include "UI/Market/MarketItems.h"
#include "UI/Market/MarketSalesRmlModel.h"
#include "UI/Market/MarketWindowBase.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <cstdint>

namespace mu::ui::window
{
// What the account has on the market (market_sales.rml), docked beside the inventory: the items for
// sale, the expired ones to collect, and the last transactions.
class CMarketSalesWindow : public CMarketWindowBase
{
public:
    CMarketSalesWindow();
    ~CMarketSalesWindow() override;

    bool Render() override;
    void OpeningProcess() override;
    void ClosingProcess() override;

private:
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

    void BindRmlModel(Rml::DataModelConstructor& c, MarketSalesRmlModel& model);
    void SyncListings();
    void SyncTexts();
    void SyncHistory();

    uint32_t m_ShownRevision = 0;
    uint32_t m_ShownHistory = 0;
    int m_PendingTakeBack = -1;
    bool m_PendingToggle = false;
    UI::Market::MarketItems m_Items;
    UI::RmlBridge::ThemedView<MarketSalesRmlModel> m_RmlView;
};
} // namespace mu::ui::window
