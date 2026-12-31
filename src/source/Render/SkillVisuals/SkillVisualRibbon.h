#pragma once

#include "Render/Renderer/MuRenderer.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

// The ribbons of the skill visuals (docs/skill-data.md "Skill visuals"): a texture drawn as a strip along a way, with
// its flat side to the camera.
namespace Render::SkillVisuals
{
// How many pieces a ribbon has, and the points between them.
constexpr std::size_t RibbonPieces = 24;
constexpr std::size_t RibbonPointCount = RibbonPieces + 1;
constexpr std::size_t RibbonVertexCount = RibbonPieces * 4;

using RibbonPoint = std::array<float, 3>;

struct RibbonLook
{
    float width = 0.f;
    // The texture's place across at the first and at the last point.
    float textureFrom = 0.f;
    float textureTo = 1.f;
    std::uint32_t color = 0;
};

// Makes the ribbon's quads along `points`, turned to a camera at `camera`.
void BuildRibbon(std::span<const RibbonPoint, RibbonPointCount> points, const RibbonLook& look,
                 const RibbonPoint& camera, std::span<mu::Vertex3D, RibbonVertexCount> vertices);

// Makes the ribbon's quads along `points` with its width along `side`, a way one unit long, wherever the camera is.
void BuildFixedRibbon(std::span<const RibbonPoint, RibbonPointCount> points, const RibbonLook& look,
                      const RibbonPoint& side, std::span<mu::Vertex3D, RibbonVertexCount> vertices);

// The way across a strip that lies along `points`, level and one unit long; none for points straight above each other.
RibbonPoint LevelSide(std::span<const RibbonPoint, RibbonPointCount> points);

// Moves every point but the first and the last away from its place, up to `most` units either way on each axis: a ray
// of lightning. The same `seed` gives the same places.
void JitterRibbon(std::span<RibbonPoint, RibbonPointCount> points, float most, std::uint32_t seed);
} // namespace Render::SkillVisuals
