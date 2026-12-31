#include "stdafx.h"
#include "UI/Market/MarketSellWindow.h"
#include "GameLogic/Items/ItemRarities.h"
#include "Render/Items/ScopedItemTint.h"

#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Market/Market.h"
#include "GameLogic/Items/TradeRestrictions.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Inventory/CarriedItems.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Market/MarketItems.h"
#include "UI/Market/MarketText.h"
#include "UI/RmlBridge/RmlElementBox.h"
#include "UI/RmlBridge/RmlNativeTextSize.h"
#include "UI/RmlBridge/RmlNumericInputFilter.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "UI/RmlBridge/RmlWindowClose.h"
#include "UI/Tooltip/LegacyTextListTooltip.h"

#include <RmlUi/Core/ElementDocument.h>

#include <utility>

using namespace mu::ui::window;
using UI::Market::Format;
using UI::Market::ForModel;
using UI::Market::PriceText;

namespace
{
namespace Market = GameLogic::Market;

constexpr uint32_t SecondsPerMinute = 60;
constexpr const char* ItemBox = "sell_item";
constexpr const char* ItemImage = "sell_icon";

std::vector<Rml::String> OptionTexts(const ITEM& item)
{
    std::vector<Rml::String> texts;
    for (const std::wstring& option : UI::Market::ItemOptions(item))
    {
        texts.push_back(ForModel(option));
    }

    return texts;
}

bool IsPriceAllowed(uint32_t price)
{
    const auto& state = Market::Received().state;
    return price > 0 && state && price >= state->minimumPrice && price <= state->maximumPrice;
}
} // namespace

CMarketSellWindow::CMarketSellWindow()
    : CMarketWindowBase(INTERFACE_MARKET_SELL),
      m_RmlView("market_sell", [this](Rml::DataModelConstructor& c, MarketSellRmlModel& model)
                { BindRmlModel(c, model); }, {{"Data/Interface/RmlUi/market_sell.rml"}},
                {.afterBuild = [this] { UI::RmlBridge::AttachNumericInputFilter(m_RmlView.Document()); }})
{
}

CMarketSellWindow::~CMarketSellWindow()
{
    Release();
}

void CMarketSellWindow::ReleaseDocument()
{
    m_RmlView.Release();
}

void CMarketSellWindow::OpeningProcess()
{
    if (!g_pNewUISystem->IsVisible(INTERFACE_INVENTORY))
    {
        g_pNewUISystem->Show(INTERFACE_INVENTORY);
    }

    CMarketWindowBase::OpeningProcess();
}

void CMarketSellWindow::ClosingProcess()
{
    m_Chosen.reset();
    m_PendingSell = false;
    m_PendingSales = false;
    m_Icon.Disable();
    SyncField(m_RmlView.Binder(), &MarketSellRmlModel::price, "price", Rml::String());
    if (std::exchange(m_TooltipShown, false))
    {
        UI::Tooltip::HideLegacyTextList();
    }
}

bool CMarketSellWindow::UpdateMouseEvent()
{
    if (CMarketWindowBase::UpdateMouseEvent())
    {
        return true;
    }

    if (CInventoryCtrl::GetPickedItem() != nullptr && IsRelease(VK_LBUTTON))
    {
        TakeHeldItem();
    }

    return false;
}

bool CMarketSellWindow::Render()
{
    const ITEM* item = FindChosenItem();
    Rml::Element* box = Document() != nullptr ? Document()->GetElementById(ItemBox) : nullptr;
    Rml::Vector2f offset;
    Rml::Vector2f size;
    const bool isPointed = item != nullptr && box != nullptr && UI::RmlBridge::IsPointerOver(box) &&
                           UI::RmlBridge::DrawnBox(*box, Rml::BoxArea::Border, offset, size);
    if (isPointed)
    {
        RenderItemInfoAtPx(offset.x + size.x / 2.f, offset.y + size.y, item, false);
    }
    else if (m_TooltipShown)
    {
        UI::Tooltip::HideLegacyTextList();
    }

    m_TooltipShown = isPointed;
    return true;
}

bool CMarketSellWindow::ChooseItemAtPointer(CInventoryCtrl* grid)
{
    const ITEM* item = grid != nullptr ? grid->FindItemAtPointer() : nullptr;
    if (item == nullptr)
    {
        return false;
    }

    Choose(*item, grid->GetIndexByItem(item));
    return true;
}

void CMarketSellWindow::Choose(const ITEM& item, int slot)
{
    const bool isInInventory = slot >= MAX_EQUIPMENT_INDEX && slot < MAX_MY_INVENTORY_EX_INDEX;
    if (!isInInventory || GameLogic::Items::IsTradeBan(&item))
    {
        UI::Market::ShowMessage(I18N::Game::MarketErrorNotSellable, true);
        return;
    }

    if (m_Chosen && m_Chosen->slot == slot && m_Chosen->type == item.Type)
    {
        return;
    }

    // Every item needs its own price: one typed for another item must not sell this one.
    m_Chosen = ChosenItem{slot, item.Type};
    SyncField(m_RmlView.Binder(), &MarketSellRmlModel::price, "price", Rml::String());
}

void CMarketSellWindow::TakeHeldItem()
{
    CPickedItem* held = CInventoryCtrl::GetPickedItem();
    const ITEM* item = held->GetItem();
    if (item != nullptr && held->GetSourceStorageType() == STORAGE_TYPE::INVENTORY)
    {
        Choose(*item, held->GetSourceLinealPos());
    }

    CInventoryCtrl::BackupPickedItem();
}

const ITEM* CMarketSellWindow::FindChosenItem() const
{
    if (!m_Chosen)
    {
        return nullptr;
    }

    for (CInventoryCtrl* grid : UI::Inventory::GetCarriedGrids())
    {
        const ITEM* item = grid != nullptr ? grid->FindItem(m_Chosen->slot) : nullptr;
        if (item != nullptr && item->Type == m_Chosen->type && grid->GetIndexByItem(item) == m_Chosen->slot)
        {
            return item;
        }
    }

    return nullptr;
}

void CMarketSellWindow::BindRmlModel(Rml::DataModelConstructor& c, MarketSellRmlModel& model)
{
    UI::RmlBridge::BindWindowClose(c, INTERFACE_MARKET_SELL);
    c.Bind("text_px", &model.textPx);
    c.Bind("bold_text_px", &model.boldTextPx);
    c.Bind("title", &model.title);
    c.Bind("hint", &model.hint);
    c.Bind("has_item", &model.hasItem);
    c.Bind("item_name", &model.itemName);
    c.Bind("item_name_color", &model.itemNameColor);
    c.RegisterArray<std::vector<Rml::String>>();
    c.Bind("item_options", &model.itemOptions);
    c.Bind("price_label", &model.priceLabel);
    c.Bind("price", &model.price);
    c.Bind("coin_unit", &model.coinUnit);
    c.Bind("price_invalid", &model.priceInvalid);
    c.Bind("price_error", &model.priceError);
    c.Bind("duration_label", &model.durationLabel);
    c.Bind("duration", &model.duration);
    c.Bind("listings_label", &model.listingsLabel);
    c.Bind("listings", &model.listings);
    c.Bind("has_commission", &model.hasCommission);
    c.Bind("income_label", &model.incomeLabel);
    c.Bind("income", &model.income);
    c.Bind("sell_text", &model.sellText);
    c.Bind("can_sell", &model.canSell);
    c.BindEventCallback("market_sell",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { m_PendingSell = true; });
    c.BindEventCallback("market_sales",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { m_PendingSales = true; });

    model.title = ForModel(I18N::Game::MarketPublish);
    model.hint = ForModel(I18N::Game::MarketDragItemHere);
    model.priceLabel = ForModel(I18N::Game::MarketPriceField);
    model.coinUnit = ForModel(UI::Market::CoinUnit());
    model.durationLabel = ForModel(I18N::Game::MarketDuration);
    model.listingsLabel = ForModel(I18N::Game::MarketListings);
    model.sellText = ForModel(I18N::Game::MarketPublish);
}

void CMarketSellWindow::Request()
{
    SocketClient->ToGameServer()->SendMarketStateRequest();
}

void CMarketSellWindow::SyncContent()
{
    // The item comes from the inventory, so the window closes with it.
    if (!g_pNewUISystem->IsVisible(INTERFACE_INVENTORY))
    {
        Close();
        return;
    }

    UI::RmlBridge::SyncNativeTextSize(m_RmlView.Binder());
    SyncField(m_RmlView.Binder(), &MarketSellRmlModel::boldTextPx, "bold_text_px",
              UI::RmlBridge::NativeTextPx(UI::Scaling::FontRole::Bold));
    SyncItem();
    SyncState();
    SyncPrice();
}

void CMarketSellWindow::SyncItem()
{
    const ITEM* item = FindChosenItem();
    if (item == nullptr)
    {
        m_Chosen.reset();
    }

    auto& binder = m_RmlView.Binder();
    SyncField(binder, &MarketSellRmlModel::hasItem, "has_item", item != nullptr);
    m_Icon.Sync(Document()->GetElementById(ItemImage), item != nullptr);
    if (item == nullptr)
    {
        return;
    }

    SyncField(binder, &MarketSellRmlModel::itemName, "item_name", UI::Market::ItemName(*item));
    SyncField(binder, &MarketSellRmlModel::itemNameColor, "item_name_color", UI::Market::ItemNameColor(*item));
    SyncField(binder, &MarketSellRmlModel::itemOptions, "item_options", OptionTexts(*item));
}

void CMarketSellWindow::SyncState()
{
    const Market::State state = Market::Received().state.value_or(Market::State{});
    auto& binder = m_RmlView.Binder();
    SyncField(binder, &MarketSellRmlModel::duration, "duration",
              ForModel(UI::Market::TimeLeftText(state.durationMinutes * SecondsPerMinute)));
    SyncField(binder, &MarketSellRmlModel::listings, "listings",
              ForModel(Format(I18N::Game::MarketCount, static_cast<int>(state.listingCount),
                              static_cast<int>(state.maximumListings))));
    SyncField(binder, &MarketSellRmlModel::hasCommission, "has_commission", state.commissionPercentage > 0);
    SyncField(binder, &MarketSellRmlModel::incomeLabel, "income_label",
              ForModel(Format(I18N::Game::MarketYouReceive, static_cast<int>(state.commissionPercentage))));
    SyncField(binder, &MarketSellRmlModel::priceError, "price_error",
              ForModel(Format(I18N::Game::MarketErrorPrice, PriceText(state.minimumPrice).c_str(),
                              PriceText(state.maximumPrice).c_str())));
}

void CMarketSellWindow::SyncPrice()
{
    auto& binder = m_RmlView.Binder();
    const Market::State state = Market::Received().state.value_or(Market::State{});
    SyncField(binder, &MarketSellRmlModel::price, "price", UI::RmlBridge::KeepDigitsOnly(m_RmlView.GetModel().price));
    const Rml::String& typed = m_RmlView.GetModel().price;
    const uint32_t price = Market::ParsePrice(typed);
    SyncField(binder, &MarketSellRmlModel::priceInvalid, "price_invalid", !typed.empty() && !IsPriceAllowed(price));
    SyncField(binder, &MarketSellRmlModel::income, "income",
              ForModel(PriceText(Market::IncomeAfterCommission(price, state.commissionPercentage))));
    SyncField(binder, &MarketSellRmlModel::canSell, "can_sell",
              state.available && m_Chosen.has_value() && IsPriceAllowed(price));
}

void CMarketSellWindow::HandleActions()
{
    if (std::exchange(m_PendingSell, false))
    {
        Sell();
    }

    if (std::exchange(m_PendingSales, false) && !g_pNewUISystem->IsVisible(INTERFACE_MARKET_SALES))
    {
        g_pNewUISystem->Show(INTERFACE_MARKET_SALES);
    }
}

void CMarketSellWindow::Sell()
{
    const uint32_t price = Market::ParsePrice(m_RmlView.GetModel().price);
    if (!m_RmlView.GetModel().canSell || FindChosenItem() == nullptr || !IsPriceAllowed(price))
    {
        return;
    }

    SocketClient->ToGameServer()->SendMarketListItemRequest(static_cast<BYTE>(m_Chosen->slot), price);
    // One click sells once: the next item needs its own price.
    m_Chosen.reset();
    SyncField(m_RmlView.Binder(), &MarketSellRmlModel::price, "price", Rml::String());
}

void CMarketSellWindow::DrawItem(const Rml::Vector2f& offset, const Rml::Vector2f& size)
{
    if (const ITEM* item = FindChosenItem())
    {
        const Render::Items::ScopedItemTint tint(GameLogic::Items::ItemTintOf(*item));
        RenderItem3D(offset.x, offset.y, size.x, size.y, item->Type, item->Level, item->ExcellentFlags,
                     item->AncientDiscriminator, true);
    }
}
