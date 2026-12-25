#pragma once

#include "UI/Chat/ChatBalloon.h"

// The name tags and speech bubbles as one framed plate each, in a theme that asks for it (ChatPlate=1 in its
// theme.ini; the plate's look is the .plate rules of its world_labels.rcss), instead of the original's
// coloured strips behind every line.
namespace UI::Chat::Plate
{
// Whether balloons are drawn as plates now: the theme wants them and the draws go to RmlUi.
bool IsActive();

// Sets the balloon's Width, Height and LineHeight, frame and tail included.
void Measure(CHAT& chat, bool gameMaster);

struct HeaderSpan
{
    int top;
    int bottom;
};

// Draws the balloon at its x, y. Returns where its names are, for the Gens mark beside them.
HeaderSpan Render(const CHAT& chat, bool gameMaster, bool highlighted);
} // namespace UI::Chat::Plate
