#pragma once

#include "UI/Tooltip/ItemTooltipRows.h"

// The item information tooltip of a theme with the ItemTooltip capability (UI/RmlBridge/RmlTheme.h), in a document of
// its own (item_tooltip.rml): in sections, beside the window the item is in. The pets' and the repair tooltip stay in
// the shared one (UI/RmlBridge/RmlTooltip.h).
namespace UI::Items::Tooltip
{
// Shows it for the item at (anchorX, anchorY) in window pixels, every frame the item is pointed at. False when it has
// no document, so the caller shows the shared tooltip instead.
bool Show(Content content, float anchorX, float anchorY);
// Once a frame, after the native UI has rendered: hides it when it was not shown again since the last call.
void ExpireUnrefreshed();
} // namespace UI::Items::Tooltip
