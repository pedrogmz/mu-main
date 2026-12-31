#include "stdafx.h"
#include "UI/Tooltip/ItemTooltipPlacement.h"

#include <algorithm>

float UI::Items::Tooltip::LeftOf(const WindowSides* window, float anchorX, float width, float gap, float viewportWidth)
{
    if (window != nullptr)
    {
        const float before = window->left - gap - width;
        if (before >= 0.f)
            return before;
        const float after = window->right + gap;
        if (after + width <= viewportWidth)
            return after;
    }
    return std::max(0.f, std::min(anchorX - width * 0.5f, viewportWidth - width));
}

float UI::Items::Tooltip::TopOf(float anchorY, float height, float margin, float viewportHeight)
{
    return std::max(margin, std::min(anchorY, viewportHeight - height - margin));
}
