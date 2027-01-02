#pragma once

// Developer tooling (MU_ITEM_SHEET builds only): replaces the frame with items on a plain background, which a script
// photographs to make the item pictures of the admin panel. See docs/item-icons.md.
namespace UI::Items::Sheet
{
#ifdef MU_ITEM_SHEET
// Draws the sheet instead of the scene. False while no sheet is asked for.
bool RenderInsteadOfScene();
#else
inline bool RenderInsteadOfScene()
{
    return false;
}
#endif
} // namespace UI::Items::Sheet
