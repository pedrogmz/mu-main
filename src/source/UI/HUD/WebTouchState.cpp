#include "stdafx.h"

#include "UI/HUD/WebTouch.h"

#include "Core/Utilities/StringUtils.h"
#include "Data/GameData/ItemData/ItemDatabase.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzInventory.h"
#include "Engine/Object/ZzzObject.h"
#include "GameLogic/Automation/Nearby.h"
#include "GameLogic/Automation/PadController.h"
#include "GameLogic/Skills/SkillManager.h"
#include "MUHelper/MuHelper.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "Scenes/SceneCore.h"
#include "UI/Chat/MessageFeed.h"
#include "UI/Combat/MonsterHealthBar.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Dialogs/MessageBox.h"
#include "UI/HUD/MainFrameWindow.h"
#include "UI/HUD/Skills/SkillRowIcon.h"
#include "UI/Inventory/CarriedItems.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Windows/CreditWin.h"
#include "UI/Windows/LoginWin.h"
#include "UI/Windows/MsgWin.h"
#include "UI/Windows/SysMenuWin.h"
#include "World/MapInfra/MapManager.h"

#include "json.hpp"

#include <algorithm>
#include <string>

namespace UI::Hud::WebTouch
{
namespace
{
using namespace mu::ui::window;

constexpr float NpcReachTiles = 4.f;
constexpr float DropReachTiles = 5.f;
// Above this the world's data is still on its way (MainScene.cpp).
constexpr int LoadingWorldReady = 30;

bool IsDialog(DWORD key)
{
    return key == INTERFACE_MESSAGEBOX || key == INTERFACE_GENERIC_CONFIRM_DIALOG ||
           key == INTERFACE_GENERIC_MENU_DIALOG;
}

// The windows that are neither part of the HUD nor always there.
template <typename Action> void ForEachOpenWindow(Action action)
{
    for (DWORD key = INTERFACE_BEGIN + 1; key < INTERFACE_END; ++key)
    {
        if (!IsDialog(key) && !g_pNewUISystem->IsImpossibleHideInterface(key) && g_pNewUISystem->IsVisible(key))
            action(key);
    }
}
} // namespace

bool IsInWorld()
{
    return SceneFlag == MAIN_SCENE && LoadingWorld < LoadingWorldReady && Hero != nullptr &&
           CharacterAttribute != nullptr && g_pNewUISystem != nullptr;
}

int NpcInReach()
{
    return GameLogic::Automation::FindNearestNpc(NpcReachTiles);
}

int DropInReach()
{
    return GameLogic::Automation::FindNearestDrop(DropReachTiles);
}

bool IsWindowOpen()
{
    bool open = false;
    ForEachOpenWindow([&open](DWORD) { open = true; });
    return open;
}

bool IsDialogOpen()
{
    return !g_MessageBox->IsEmpty() || g_pNewUISystem->IsVisible(INTERFACE_MSG_WINDOW) || g_pNewUISystem->IsVisible(INTERFACE_GENERIC_CONFIRM_DIALOG) ||
           g_pNewUISystem->IsVisible(INTERFACE_GENERIC_MENU_DIALOG);
}

void CloseWindows()
{
    ForEachOpenWindow([](DWORD key) { g_pNewUISystem->Hide(key); });
}
} // namespace UI::Hud::WebTouch

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

namespace
{
using nlohmann::json;
using namespace UI::Hud;

int CountPotions(Data::Items::ItemTag tag)
{
    int count = 0;
    for (mu::ui::window::CInventoryCtrl* grid : UI::Inventory::GetCarriedGrids())
    {
        if (grid == nullptr)
            continue;
        for (const int type : g_ItemDatabase.GetItemTypesWithTagInUseOrder(tag))
            count += grid->GetItemCount(static_cast<short>(type));
    }
    return count;
}

json HeroState()
{
    return {{"name", StringUtils::WideToNarrow(Hero->ID)},
            {"level", CharacterAttribute->Level},
            {"life", CharacterAttribute->Life},
            {"lifeMax", CharacterAttribute->LifeMax},
            {"mana", CharacterAttribute->Mana},
            {"manaMax", CharacterAttribute->ManaMax},
            {"x", Hero->PositionX},
            {"y", Hero->PositionY},
            {"safeZone", Hero->SafeZone},
            {"dead", Hero->Dead > 0}};
}

json TargetState()
{
    const CHARACTER* target = GameLogic::Automation::Pad().Target();
    if (target == nullptr)
        return nullptr;
    const float health = UI::Combat::HealthBar::ShownHealth(target->HealthStatus);
    return {{"name", StringUtils::WideToNarrow(target->ID)},
            {"percent", UI::Combat::HealthBar::ShownPercent(health)}};
}

// The share of the skill's cooldown still to go, 0 when it is ready.
float CooldownLeft(ActionSkillType skill)
{
    const int slot = skill <= AT_SKILL_UNDEFINED ? -1 : gSkillManager.FindSkillIndex(skill);
    if (slot < 0)
        return 0.f;
    const int delay = g_SkillDatabase.Get(CharacterAttribute->Skill[slot]).Delay;
    const int left = CharacterAttribute->SkillDelay[slot];
    return delay > 0 && left > 0 ? std::min(1.f, static_cast<float>(left) / static_cast<float>(delay)) : 0.f;
}

json ButtonsState()
{
    using GameLogic::Automation::PadSlots;
    json buttons = json::array();
    const PadSlots& slots = GameLogic::Automation::Pad().Slots();
    for (int slot = 0; slot < PadSlots::Count; ++slot)
    {
        const ActionSkillType skill = slots.Skill(slot);
        buttons.push_back({{"skill", static_cast<int>(skill)},
                           {"auto", slots.IsAuto(slot)},
                           {"cooldown", CooldownLeft(skill)},
                           {"known", skill == AT_SKILL_UNDEFINED || (skill > AT_SKILL_UNDEFINED && gSkillManager.FindSkillIndex(skill) >= 0)}});
    }
    return buttons;
}

// What a tap on the page's action button would do now.
json ActionState()
{
    if (const int npc = WebTouch::NpcInReach(); npc != GameLogic::Automation::NothingNearby)
        return {{"kind", "talk"}, {"name", StringUtils::WideToNarrow(CharactersClient[npc].ID)}};
    if (const int drop = WebTouch::DropInReach(); drop != GameLogic::Automation::NothingNearby)
        return {{"kind", "pickup"},
                {"name", StringUtils::WideToNarrow(GetItemDisplayName(&Items[drop].Item).c_str())}};
    return nullptr;
}

json WorldState()
{
    return {{"hero", HeroState()},
            {"map", StringUtils::WideToNarrow(gMapManager.GetMapName(gMapManager.WorldActive))},
            {"target", TargetState()},
            {"buttons", ButtonsState()},
            {"action", ActionState()},
            {"experience", g_pMainFrame != nullptr ? g_pMainFrame->GetExperiencePercent() : 0.f},
            {"lifePotions", CountPotions(Data::Items::ItemTag::HealingPotion)},
            {"manaPotions", CountPotions(Data::Items::ItemTag::ManaPotion)},
            {"helper", MUHelper::g_MuHelper.IsActive()},
            {"window", WebTouch::IsWindowOpen()},
            {"dialog", WebTouch::IsDialogOpen()},
            {"typing", RmlUiRuntime::Instance().IsTextInputActive()}};
}

bool IsButtonSkill(int skill)
{
    if (skill == 0 || (skill >= AT_SKILL_STUN && skill <= AT_SKILL_REMOVAL_BUFF))
        return false;
    const BYTE useType = g_SkillDatabase.Get(skill).SkillUseType;
    return useType != SKILL_USE_TYPE_MASTER && useType != SKILL_USE_TYPE_MASTERLEVEL;
}

json SkillState(int skill)
{
    const SKILL_ATTRIBUTE& row = g_SkillDatabase.Get(skill);
    const UI::Skills::Icon::SkillIcon icon = UI::Skills::Icon::ResolveRowIcon(skill, row);
    return {{"skill", skill},
            {"name", StringUtils::WideToNarrow(row.Name)},
            {"atlas", static_cast<int>(icon.atlas)},
            {"column", icon.column},
            {"row", icon.row}};
}

// The text stays valid until the next call; ccall copies it at once. A name cut inside a character does not throw.
const char* Answer(const json& state)
{
    static std::string text;
    text = state.dump(-1, ' ', false, json::error_handler_t::replace);
    return text.c_str();
}
} // namespace

extern "C" {

// JSON: {"scene": "login" | "world" | "other", ...WorldState}.
EMSCRIPTEN_KEEPALIVE
const char* MuWeb_TouchState()
{
    if (!WebTouch::IsInWorld())
    {
        const bool login = SceneFlag == LOG_IN_SCENE && g_LoginWin.IsVisible();
        const bool dialog = g_MsgWin.IsVisible() || g_SysMenuWin.IsVisible() || g_CreditWin.IsVisible();
        return Answer({{"scene", login ? "login" : "other"}, {"dialog", dialog}});
    }
    json state = WorldState();
    state["scene"] = "world";
    return Answer(state);
}

// JSON: the hero's skills a button can cast, each with its icon's cell in an atlas (UI::Skills::Icon::Atlas).
EMSCRIPTEN_KEEPALIVE
const char* MuWeb_TouchSkills()
{
    json skills = json::array();
    if (!WebTouch::IsInWorld())
        return Answer(skills);
    for (int slot = 0; slot < MAX_MAGIC; ++slot)
    {
        if (const int skill = CharacterAttribute->Skill[slot]; IsButtonSkill(skill))
            skills.push_back(SkillState(skill));
    }
    return Answer(skills);
}

// JSON: the chat and system messages after message `number`, oldest first; "type" as MESSAGE_TYPE.
EMSCRIPTEN_KEEPALIVE
const char* MuWeb_TouchMessages(int number)
{
    json messages = json::array();
    for (const UI::Chat::MessageFeed::Message& message : UI::Chat::Feed().After(static_cast<std::uint32_t>(number)))
    {
        messages.push_back({{"number", message.number},
                            {"type", static_cast<int>(message.type)},
                            {"sender", StringUtils::WideToNarrow(message.sender.c_str())},
                            {"text", StringUtils::WideToNarrow(message.text.c_str())}});
    }
    return Answer(messages);
}

} // extern "C"
#endif
