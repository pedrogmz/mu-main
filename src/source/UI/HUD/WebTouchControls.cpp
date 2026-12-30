#include "stdafx.h"

// The web page's touch controls: the page draws the stick, the buttons and the chat over the canvas and drives the
// client through these calls. What it shows comes from WebTouchState.cpp. docs/web-touch-controls.md lists both.
#ifdef __EMSCRIPTEN__
#include <emscripten.h>

#include "Camera/CameraManager.h"
#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Automation/Nearby.h"
#include "GameLogic/Automation/PadController.h"
#include "GameLogic/Automation/Talk.h"
#include "MUHelper/MuHelper.h"
#include "UI/Core/WindowSystem.h"
#include "UI/HUD/ChatInputBox.h"
#include "UI/HUD/TouchHud.h"
#include "UI/HUD/WebTouch.h"
#include "UI/Inventory/MyInventory.h"

using namespace UI::Hud;
using GameLogic::Automation::Pad;

namespace
{
// The windows the page has a button of its own for; the others are in WebTopButtons.cpp.
enum class TouchWindow
{
    HelperSettings = 0,
    MoveMap = 1,
    Party = 2,
    Quest = 3,
};

DWORD InterfaceOf(TouchWindow window)
{
    switch (window)
    {
    case TouchWindow::HelperSettings: return mu::ui::window::INTERFACE_MUHELPER;
    case TouchWindow::MoveMap: return mu::ui::window::INTERFACE_MOVEMAP;
    case TouchWindow::Party: return mu::ui::window::INTERFACE_PARTY;
    case TouchWindow::Quest: return mu::ui::window::INTERFACE_MYQUEST;
    }
    return mu::ui::window::INTERFACE_BEGIN;
}

bool CanOpenWindows()
{
    return WebTouch::IsInWorld() && g_pNewUIHotKey != nullptr && g_pNewUIHotKey->CanToggleWindowByButton();
}
} // namespace

extern "C" {

// The page draws the play screen's controls (1) or leaves the client's own HUD (0).
EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchEnable(int enabled)
{
    TouchHud::Instance().SetEnabled(enabled != 0);
    if (enabled == 0)
        Pad().ReleaseAll();
}

EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchStick(float forward, float strafe)
{
    Pad().SetStick(forward, strafe);
}

// Button 0 attacks, 1 and 2 are the skill buttons; skill 0 is the plain attack. A skill the hero has not learned
// leaves the button with nothing it can do.
EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchAssign(int button, int skill)
{
    Pad().Slots().Assign(button, static_cast<ActionSkillType>(skill));
}

EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchHold(int button, int held)
{
    Pad().Slots().SetHeld(button, held != 0);
}

EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchAuto(int button, int on)
{
    Pad().Slots().SetAuto(button, on != 0);
}

// Every finger is off the screen, or the page lost the focus.
EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchReleaseAll()
{
    Pad().ReleaseAll();
}

// Drinks one life (0) or mana (1) potion; 0 when there is none or the last one still counts.
EMSCRIPTEN_KEEPALIVE
int MuWeb_TouchDrink(int potion)
{
    if (!WebTouch::IsInWorld() || g_pMyInventory == nullptr)
        return 0;
    const int slot = potion == 0 ? g_pMyInventory->FindHealingItemIndex() : g_pMyInventory->FindManaItemIndex();
    return slot != -1 && SendRequestUse(slot, 0) ? 1 : 0;
}

// Talks to the NPC the state names, else picks up the drop it names.
EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchInteract()
{
    if (!WebTouch::IsInWorld())
        return;
    if (const int npc = WebTouch::NpcInReach(); npc != GameLogic::Automation::NothingNearby)
        GameLogic::Automation::TalkToNpc(npc);
    else if (const int drop = WebTouch::DropInReach(); drop != GameLogic::Automation::NothingNearby)
        Pad().PickUp(drop);
}

EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchHelper()
{
    if (WebTouch::IsInWorld())
        MUHelper::g_MuHelper.Toggle();
}

// A TouchWindow by its number: opens it, or closes it when open.
EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchWindow(int window)
{
    const DWORD key = InterfaceOf(static_cast<TouchWindow>(window));
    if (key != mu::ui::window::INTERFACE_BEGIN && CanOpenWindows())
        g_pNewUISystem->Toggle(key);
}

// Closes the open windows, not a dialog that waits for an answer.
EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchCloseWindows()
{
    if (WebTouch::IsInWorld())
        WebTouch::CloseWindows();
}

// The camera's zoom as a percentage of the usual view; below 100 shows more of the map.
EMSCRIPTEN_KEEPALIVE
void MuWeb_TouchZoom(float percent)
{
    CameraManager::Instance().SetZoomPercent(percent);
}

// Sends a chat line, UTF-8. `channel` as CChatInputBox::INPUT_MESSAGE_TYPE; `whisperTo` empty for none. 0 when it
// comes too soon after the last one.
EMSCRIPTEN_KEEPALIVE
int MuWeb_TouchSay(const char* text, const char* whisperTo, int channel)
{
    if (!WebTouch::IsInWorld() || g_pChatInputBox == nullptr || text == nullptr || whisperTo == nullptr)
        return 0;
    return g_pChatInputBox->SendText(StringUtils::NarrowToWide(text), StringUtils::NarrowToWide(whisperTo), channel)
               ? 1
               : 0;
}

} // extern "C"
#endif
