#include "stdafx.h"

#include "SkillVisualRibbon.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace Render::SkillVisuals
{
namespace
{
RibbonPoint Subtract(const RibbonPoint& a, const RibbonPoint& b)
{
    return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

RibbonPoint Cross(const RibbonPoint& a, const RibbonPoint& b)
{
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

// The way across the ribbon at a point, `half` units long; none where the ribbon has no length or points at the
// camera.
RibbonPoint Across(const RibbonPoint& along, const RibbonPoint& toCamera, float half)
{
    constexpr float Shortest = 1e-4f;
    const RibbonPoint across = Cross(along, toCamera);
    const float length = std::sqrt(across[0] * across[0] + across[1] * across[1] + across[2] * across[2]);
    if (length < Shortest)
    {
        return {};
    }
    const float scale = half / length;
    return {across[0] * scale, across[1] * scale, across[2] * scale};
}

// The quads between `points`, each point drawn as wide as its way across.
void BuildStrip(std::span<const RibbonPoint, RibbonPointCount> points,
                std::span<const RibbonPoint, RibbonPointCount> across, const RibbonLook& look,
                std::span<mu::Vertex3D, RibbonVertexCount> vertices)
{
    const auto vertex = [&](std::size_t point, float side) -> mu::Vertex3D
    {
        const RibbonPoint& at = points[point];
        const RibbonPoint& out = across[point];
        const float way = static_cast<float>(point) / static_cast<float>(RibbonPieces);
        const float u = look.textureFrom + (look.textureTo - look.textureFrom) * way;
        const float v = side > 0.f ? 0.f : 1.f;
        return {at[0] + out[0] * side, at[1] + out[1] * side, at[2] + out[2] * side, 0.f, 0.f, 0.f, u, v, look.color};
    };
    for (std::size_t piece = 0; piece < RibbonPieces; ++piece)
    {
        const std::size_t first = piece * 4;
        vertices[first] = vertex(piece, 1.f);
        vertices[first + 1] = vertex(piece, -1.f);
        vertices[first + 2] = vertex(piece + 1, -1.f);
        vertices[first + 3] = vertex(piece + 1, 1.f);
    }
}
} // namespace

void BuildRibbon(std::span<const RibbonPoint, RibbonPointCount> points, const RibbonLook& look,
                 const RibbonPoint& camera, std::span<mu::Vertex3D, RibbonVertexCount> vertices)
{
    std::array<RibbonPoint, RibbonPointCount> across;
    for (std::size_t i = 0; i < RibbonPointCount; ++i)
    {
        const RibbonPoint& before = points[i > 0 ? i - 1 : 0];
        const RibbonPoint& after = points[std::min(i + 1, RibbonPointCount - 1)];
        across[i] = Across(Subtract(after, before), Subtract(camera, points[i]), look.width * 0.5f);
    }
    BuildStrip(points, across, look, vertices);
}

void BuildFixedRibbon(std::span<const RibbonPoint, RibbonPointCount> points, const RibbonLook& look,
                      const RibbonPoint& side, std::span<mu::Vertex3D, RibbonVertexCount> vertices)
{
    const float half = look.width * 0.5f;
    std::array<RibbonPoint, RibbonPointCount> across;
    across.fill({side[0] * half, side[1] * half, side[2] * half});
    BuildStrip(points, across, look, vertices);
}

RibbonPoint LevelSide(std::span<const RibbonPoint, RibbonPointCount> points)
{
    constexpr RibbonPoint Up{0.f, 0.f, 1.f};
    return Across(Subtract(points.back(), points.front()), Up, 1.f);
}

void JitterRibbon(std::span<RibbonPoint, RibbonPointCount> points, float most, std::uint32_t seed)
{
    std::minstd_rand random(seed);
    const float range = static_cast<float>(std::minstd_rand::max() - std::minstd_rand::min());
    for (std::size_t i = 1; i + 1 < points.size(); ++i)
    {
        for (float& axis : points[i])
        {
            axis += most * (2.f * static_cast<float>(random() - std::minstd_rand::min()) / range - 1.f);
        }
    }
}
} // namespace Render::SkillVisuals
