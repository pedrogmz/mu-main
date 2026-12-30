#pragma once

// Where the item tooltip goes, free of RmlUi so it can be tested on its own. All in window pixels.
namespace UI::Items::Tooltip
{
struct WindowSides
{
    float left = 0.f;
    float right = 0.f;
};

// Its left edge: beside the item's window, on the left, or on the right where the left has no room; without a window,
// or with room on neither side, centred over the anchor. Inside the viewport either way.
float LeftOf(const WindowSides* window, float anchorX, float width, float gap, float viewportWidth);
// Its top edge: at the anchor, moved up as far as it needs to end `margin` before the bottom of the screen.
float TopOf(float anchorY, float height, float margin, float viewportHeight);
} // namespace UI::Items::Tooltip
