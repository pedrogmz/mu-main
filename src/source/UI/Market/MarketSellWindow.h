#pragma once

#include "UI/Inventory/ItemCameraTarget.h"
#include "UI/Market/MarketSellRmlModel.h"
#include "UI/Market/MarketWindowBase.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <cstdint>
#include <optional>

namespace mu::ui::window
{
class CInventoryCtrl;

// Puts one item of the inventory on the market (market_sell.rml), docked beside the inventory. The item
// stays where it is until the server takes it: the window only remembers its slot.
class CMarketSellWindow : public CMarketWindowBase
{
public:
    CMarketSellWindow();
    ~CMarketSellWindow() override;

    // A right click on an item of the inventory. Returns false when there is none under the pointer.
    bool ChooseItemAtPointer(CInventoryCtrl* grid);

    bool UpdateMouseEvent() override;
    bool Render() override;
    void OpeningProcess() override;
    void ClosingProcess() override;

private:
    struct ChosenItem
    {
        int slot = -1;
        short type = -1;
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

    void BindRmlModel(Rml::DataModelConstructor& c, MarketSellRmlModel& model);
    void Choose(const ITEM& item, int slot);
    // Takes the item the player holds over the window, and puts it back into the inventory.
    void TakeHeldItem();
    // The chosen item in the inventory; null when there is none, or it isn't there anymore.
    const ITEM* FindChosenItem() const;
    void SyncItem();
    void SyncState();
    void SyncPrice();
    void Sell();
    void DrawItem(const Rml::Vector2f& offset, const Rml::Vector2f& size);

    std::optional<ChosenItem> m_Chosen;
    bool m_PendingSell = false;
    bool m_PendingSales = false;
    bool m_TooltipShown = false;
    UI::Items::ItemCameraTarget m_Icon{[this](const Rml::Vector2f& offset, const Rml::Vector2f& size)
                                       { DrawItem(offset, size); }};
    UI::RmlBridge::ThemedView<MarketSellRmlModel> m_RmlView;
};
} // namespace mu::ui::window
