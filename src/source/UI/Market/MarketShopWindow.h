#pragma once

#include "UI/Market/MarketItems.h"
#include "UI/Market/MarketShopRmlModel.h"
#include "UI/Market/MarketWindowBase.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <cstdint>
#include <optional>
#include <string>

namespace mu::ui::window
{
// The items one character sells (market_shop.rml), in the market's place. Closing it goes back there, unless it was
// opened from the seller's stall in Loren Market.
class CMarketShopWindow : public CMarketWindowBase
{
public:
    CMarketShopWindow();
    ~CMarketShopWindow() override;

    // Opens the window for a seller, given in UTF-8.
    void Open(const std::string& sellerName);
    // Opens the window for the stall of a seller.
    void OpenStall(uint16_t stallKey, const wchar_t* sellerName);

    bool Render() override;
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
    void Close() override;

    void ShowSeller(std::string sellerName);
    void BindRmlModel(Rml::DataModelConstructor& c, MarketShopRmlModel& model);
    void SyncListings();

    std::string m_SellerName;
    // The character which stands for the stall, when the window was opened there.
    std::optional<uint16_t> m_StallKey;
    uint32_t m_ShownRevision = 0;
    int m_PendingPurchase = -1;
    bool m_PendingClose = false;
    UI::Market::MarketItems m_Items;
    UI::RmlBridge::ThemedView<MarketShopRmlModel> m_RmlView;
};
} // namespace mu::ui::window
