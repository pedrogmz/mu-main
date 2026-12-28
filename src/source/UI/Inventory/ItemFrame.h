#pragma once

// An item drawn as large as a box allows, in its middle: a shop's picture, where each item fills its own
// frame instead of keeping one size among the others as in the inventory.
namespace UI::Items
{
struct ItemFrame
{
    // The draw scale (Render::Items::ScopedItemDrawScale), and where RenderItem3D() draws the item.
    float drawScale = 1.f;
    float x = 0.f;
    float y = 0.f;
    float width = 0.f;
    float height = 0.f;
};

// The frame of an item `cellsWide` x `cellsHigh` cells in a box, in window pixels, where an item's own size is
// `cellPixels` a cell. An item of one cell keeps some room around it.
[[nodiscard]] ItemFrame FrameItem(float boxX, float boxY, float boxWidth, float boxHeight, int cellsWide, int cellsHigh,
                                  float cellPixels);
} // namespace UI::Items
