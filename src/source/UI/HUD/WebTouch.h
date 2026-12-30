#pragma once

// What the web page's touch controls ask about the play screen (WebTouchControls.cpp and WebTouchState.cpp).
namespace UI::Hud::WebTouch
{
// The hero is in the world and its data has arrived.
[[nodiscard]] bool IsInWorld();

// The slot of the NPC (CharactersClient) or the drop (Items) a tap on the page's action button is for, or
// GameLogic::Automation::NothingNearby.
[[nodiscard]] int NpcInReach();
[[nodiscard]] int DropInReach();

// A window the player opened, or a dialog that waits for an answer, is on the play screen.
[[nodiscard]] bool IsWindowOpen();
[[nodiscard]] bool IsDialogOpen();
void CloseWindows();
} // namespace UI::Hud::WebTouch
