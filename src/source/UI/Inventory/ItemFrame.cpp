#include "ItemFrame.h"

#include <algorithm>

namespace UI::Items
{
namespace
{
// The fewest cells a side is fitted as, so that a one-cell item doesn't look as large as a wing.
constexpr float SmallestFittedSide = 1.4f;
} // namespace

ItemFrame FrameItem(float boxX, float boxY, float boxWidth, float boxHeight, int cellsWide, int cellsHigh,
                    float cellPixels)
{
    if (boxWidth <= 0.f || boxHeight <= 0.f || cellsWide <= 0 || cellsHigh <= 0 || cellPixels <= 0.f)
        return {1.f, boxX, boxY, boxWidth, boxHeight};
    const float fittedCell = std::min(boxWidth / std::max(static_cast<float>(cellsWide), SmallestFittedSide),
                                      boxHeight / std::max(static_cast<float>(cellsHigh), SmallestFittedSide));
    const float width = cellsWide * fittedCell;
    const float height = cellsHigh * fittedCell;
    return {fittedCell / cellPixels, boxX + (boxWidth - width) * 0.5f, boxY + (boxHeight - height) * 0.5f, width,
            height};
}
} // namespace UI::Items
