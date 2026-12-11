#include "Render/Renderer/VertexDataTexels.h"

namespace Render
{
std::size_t SplitTexelRange(std::uint32_t first, std::uint32_t count, std::uint32_t width, TexelRegions& regions)
{
    if (count == 0u || width == 0u)
    {
        return 0u;
    }

    std::size_t filled = 0u;
    std::uint32_t texel = first;
    std::uint32_t remaining = count;

    const std::uint32_t column = texel % width;
    if (column != 0u)
    {
        const std::uint32_t rowRest = width - column < remaining ? width - column : remaining;
        regions[filled++] = {column, texel / width, rowRest, 1u, texel};
        texel += rowRest;
        remaining -= rowRest;
    }

    const std::uint32_t fullRows = remaining / width;
    if (fullRows > 0u)
    {
        regions[filled++] = {0u, texel / width, width, fullRows, texel};
        texel += fullRows * width;
        remaining -= fullRows * width;
    }

    if (remaining > 0u)
    {
        regions[filled++] = {0u, texel / width, remaining, 1u, texel};
    }
    return filled;
}
} // namespace Render
