#pragma once

#include "Core/Globals/_enum.h"
#include "Core/Globals/_types.h"

// Character selection with one character on stage: the selected one stands alone in the middle of the screen, close
// to the camera, and the player turns it. While a character is being created, the chosen class stands there instead.
// For the themes that declare it (UI::RmlBridge::ThemeHasCharacterStage()); the others keep the original's row of
// characters.
namespace Scenes::CharacterStage
{
// Whether the running scene is character selection under such a theme.
bool IsActive();

// Every frame before the characters move: puts the shown one on stage and the others out of sight. After a switch
// to a theme without a stage, puts everyone back in their own places.
void Update();

// The CharactersClient index of the character on stage: the class preview, or the selected one; -1 for none.
int ShownSlot();

// The scene's camera for the current window. False while the stage is not active.
bool GetCamera(vec3_t position, vec3_t angle);

// Turns the character by eighths of a turn, over a moment.
void Turn(int eighths);
// Turns it with a drag of `pixels` window pixels, at once.
void Drag(int pixels);

// Selects the first character of the list if none is selected; the stage always shows one.
void SelectAnyCharacter();
void SelectCharacter(int slot);

// Shows a fresh character of `baseClass`, as the server would create it, until HideClassPreview().
void ShowClassPreview(CLASS_TYPE baseClass);
void HideClassPreview();
} // namespace Scenes::CharacterStage
