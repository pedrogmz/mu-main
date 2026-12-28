#include "stdafx.h"
#include "UI/Market/MarketText.h"

#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzInventory.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"

#include <cstdarg>
#include <cwchar>
#include <ctime>

namespace UI::Market
{
namespace
{
namespace Items = GameLogic::Market;

constexpr uint32_t SecondsPerMinute = 60;
constexpr uint32_t SecondsPerHour = 60 * SecondsPerMinute;
constexpr uint32_t SecondsPerDay = 24 * SecondsPerHour;
constexpr size_t TextCapacity = 256;
constexpr size_t NumberCapacity = 32;

std::wstring SuccessText(Items::ActionKind action)
{
    switch (action)
    {
    case Items::ActionKind::ListItem:
        return I18N::Game::MarketItemListed;
    case Items::ActionKind::Buy:
        return I18N::Game::MarketItemBought;
    case Items::ActionKind::TakeBack:
        return I18N::Game::MarketItemReturned;
    }

    return {};
}

std::wstring PriceRangeText()
{
    const auto& state = Items::Received().state;
    if (!state)
    {
        return I18N::Game::MarketErrorFailed;
    }

    return Format(I18N::Game::MarketErrorPrice, PriceText(state->minimumPrice).c_str(),
                  PriceText(state->maximumPrice).c_str());
}
} // namespace

std::wstring Format(const wchar_t* format, ...)
{
    wchar_t text[TextCapacity] = {};
    va_list arguments;
    va_start(arguments, format);
    std::vswprintf(text, TextCapacity, format, arguments);
    va_end(arguments);
    return text;
}

Rml::String ForModel(const std::wstring& text)
{
    return StringUtils::WideToNarrow(text.c_str());
}

std::wstring PriceText(uint32_t price)
{
    wchar_t number[NumberCapacity] = {};
    ConvertGold(static_cast<double>(price), number);
    return Format(I18N::Game::MarketPrice, number);
}

std::wstring CoinUnit()
{
    std::wstring unit = Format(I18N::Game::MarketPrice, L"");
    std::erase(unit, L' ');
    return unit;
}

std::wstring TimeLeftText(uint32_t secondsLeft)
{
    if (secondsLeft == 0)
    {
        return I18N::Game::MarketExpired;
    }

    if (secondsLeft >= SecondsPerDay)
    {
        return Format(I18N::Game::MarketDays, static_cast<int>((secondsLeft + SecondsPerDay / 2) / SecondsPerDay));
    }

    if (secondsLeft >= SecondsPerHour)
    {
        return Format(I18N::Game::MarketHours, static_cast<int>(secondsLeft / SecondsPerHour));
    }

    return Format(I18N::Game::MarketMinutes, static_cast<int>(secondsLeft / SecondsPerMinute) + 1);
}

std::wstring TimestampText(uint32_t secondsSince1970)
{
    const std::time_t time = secondsSince1970;
    const std::tm* local = std::localtime(&time);
    if (local == nullptr)
    {
        return {};
    }

    wchar_t text[NumberCapacity] = {};
    std::wcsftime(text, NumberCapacity, L"%d/%m %H:%M", local);
    return text;
}

std::wstring ActionResultText(const Items::ActionResult& result)
{
    switch (result.result)
    {
    case Items::ResultCode::Success:
        return SuccessText(result.action);
    case Items::ResultCode::NotAvailable:
        return I18N::Game::MarketErrorNotAvailable;
    case Items::ResultCode::ItemNotFound:
        return I18N::Game::MarketErrorItemNotFound;
    case Items::ResultCode::ItemNotSellable:
        return I18N::Game::MarketErrorNotSellable;
    case Items::ResultCode::PriceNotAllowed:
        return PriceRangeText();
    case Items::ResultCode::TooManyListings:
        return I18N::Game::MarketErrorTooMany;
    case Items::ResultCode::ListingNotFound:
        return I18N::Game::MarketErrorSold;
    case Items::ResultCode::OwnListing:
        return I18N::Game::MarketErrorOwn;
    case Items::ResultCode::NotEnoughCoins:
        return I18N::Game::MarketErrorCoins;
    case Items::ResultCode::InventoryFull:
        return I18N::Game::MarketErrorInventoryFull;
    case Items::ResultCode::Failed:
        break;
    }

    return I18N::Game::MarketErrorFailed;
}

void ShowMessage(const std::wstring& text, bool isError)
{
    g_pSystemLogBox->AddText(text.c_str(), isError ? mu::ui::window::TYPE_ERROR_MESSAGE
                                                   : mu::ui::window::TYPE_SYSTEM_MESSAGE);
}
} // namespace UI::Market
