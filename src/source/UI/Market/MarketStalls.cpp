#include "stdafx.h"
#include "UI/Market/MarketStalls.h"

#include "Engine/Object/ZzzCharacter.h"
#include "GameLogic/Items/PersonalShopTitleImp.h"
#include "I18N/All.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Market/MarketText.h"

#include <algorithm>
#include <iterator>

namespace UI::Market
{
namespace
{
// The conversations and the trade in which the server lets nobody visit a stall.
constexpr DWORD BlockingWindows[] = {
    mu::ui::window::INTERFACE_NPCSHOP,      mu::ui::window::INTERFACE_STORAGE,      mu::ui::window::INTERFACE_TRADE,
    mu::ui::window::INTERFACE_MIXINVENTORY, mu::ui::window::INTERFACE_LUCKYITEMWND,
};
} // namespace

void ShowStalls(const std::vector<GameLogic::Market::Stall>& stalls)
{
    for (const auto& stall : stalls)
    {
        const int index = FindCharacterIndex(stall.characterKey);
        if (index < 0 || index >= MAX_CHARACTERS_CLIENT)
        {
            continue;
        }

        CHARACTER* character = &CharactersClient[index];
        AddShopTitle(stall.characterKey, character, Format(I18N::Game::MarketItemsForSale, stall.itemCount));
        CPersonalShopTitleImp::GetObjPtr()->MarkAsMarketStall(character);
    }
}

bool OpenStall(CHARACTER* character)
{
    if (character == nullptr || !CPersonalShopTitleImp::GetObjPtr()->IsMarketStall(character))
    {
        return false;
    }

    g_pMarketShopWindow->OpenStall(static_cast<uint16_t>(character->Key), character->ID);
    return true;
}

bool IsClickableStall(int characterIndex)
{
    return characterIndex >= 0 && characterIndex < MAX_CHARACTERS_CLIENT &&
           CPersonalShopTitleImp::GetObjPtr()->IsMarketStall(&CharactersClient[characterIndex]) &&
           std::none_of(
               std::begin(BlockingWindows), std::end(BlockingWindows),
               [](DWORD window) { return g_pNewUISystem->IsVisible(window); });
}
} // namespace UI::Market
