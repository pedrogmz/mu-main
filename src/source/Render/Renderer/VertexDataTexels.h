#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace Render
{
// The browser tier (MU_WEB_GPU_TIER in src/shaders/web_tier.hlsli) reads the skinned draws' bones and the terrain
// heights from integer textures instead of vertex storage buffers, which WebGL2 and WebGPU compatibility mode lack.
// Each texture is a fixed number of texels wide and holds its buffer's words in order, left to right, top to bottom.
#ifdef __EMSCRIPTEN__
inline constexpr bool kVertexDataInTextures = true;
#else
inline constexpr bool kVertexDataInTextures = false;
#endif

// One bone row (float4) per RGBA32_UINT texel. Keep in step with BoneTexelsWidth in web_tier.hlsli.
inline constexpr std::uint32_t kBoneTexelsWidth = 1024u;
inline constexpr std::uint32_t kBoneTexelBytes = 16u;
// One 32-bit word of TerrainHeightGrid per R32_UINT texel. Keep in step with TerrainTexelsWidth in web_tier.hlsli.
inline constexpr std::uint32_t kTerrainTexelsWidth = 256u;
inline constexpr std::uint32_t kTerrainTexelBytes = 4u;

// A rectangle of a texture's texels; `firstTexel` is the index of its top-left texel among them all.
struct TexelRegion
{
    std::uint32_t x;
    std::uint32_t y;
    std::uint32_t width;
    std::uint32_t height;
    std::uint32_t firstTexel;
};

// At most three rectangles: the rest of the first row, the full rows, the start of the last row.
using TexelRegions = std::array<TexelRegion, 3>;

// The rectangles that cover texels [first, first + count) of a texture `width` texels wide, in order; returns how many
// of `regions` it filled (0 for an empty range or width).
std::size_t SplitTexelRange(std::uint32_t first, std::uint32_t count, std::uint32_t width, TexelRegions& regions);

// The rows a texture `width` texels wide needs for `texels` texels.
[[nodiscard]] constexpr std::uint32_t TexelRows(std::uint32_t texels, std::uint32_t width)
{
    return width == 0u ? 0u : texels / width + (texels % width != 0u ? 1u : 0u);
}
} // namespace Render
