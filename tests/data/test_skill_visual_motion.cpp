#include "stdafx.h"

#include "doctest.h"

#include "Render/SkillVisuals/SkillVisualMotion.h"
#include "Render/SkillVisuals/SkillVisualRibbon.h"

#include <array>
#include <cmath>

using namespace Render::SkillVisuals;

namespace
{
// A straight way of 240 units along y, at height 0.
std::array<RibbonPoint, RibbonPointCount> StraightWay()
{
    std::array<RibbonPoint, RibbonPointCount> points{};
    for (std::size_t i = 0; i < points.size(); ++i)
    {
        points[i] = {0.f, static_cast<float>(i) * 10.f, 0.f};
    }
    return points;
}
} // namespace

TEST_CASE("Skill visuals: a steady speed covers a way in distance / speed [render][skills]")
{
    CHECK(SecondsAtFirstSpeed(2.0, 1.0) == doctest::Approx(2.0));
    CHECK(SecondsToCover(600.0, 300.0, 1.0, 5.0) == doctest::Approx(2.0));
    CHECK(SecondsToCover(600.0, 0.0, 1.0, 5.0) == doctest::Approx(0.0));
    CHECK(SecondsToCover(6000.0, 300.0, 1.0, 5.0) == doctest::Approx(5.0));
}

TEST_CASE("Skill visuals: a growing speed gets there when its way is as long as the distance [render][skills]")
{
    // Three frames of 1, 1.2 and 1.44 times the first speed.
    CHECK(SecondsAtFirstSpeed(3.0 / 25.0, 1.2) == doctest::Approx(3.64 / 25.0));
    const double seconds = SecondsToCover(600.0, 300.0, 1.2, 5.0);
    CHECK(seconds < 2.0);
    CHECK(300.0 * SecondsAtFirstSpeed(seconds, 1.2) == doctest::Approx(600.0));
}

TEST_CASE("Skill visuals: a shrinking speed that never gets there takes the longest time [render][skills]")
{
    CHECK(SecondsToCover(600.0, 300.0, 0.5, 5.0) == doctest::Approx(5.0));
}

TEST_CASE("Skill visuals: a ribbon has its width across the way and shows its texture along it [render][skills]")
{
    const auto points = StraightWay();
    std::array<mu::Vertex3D, RibbonVertexCount> vertices{};
    BuildRibbon(points, {30.f, 1.f, 3.f, 0xffffffffu}, {0.f, 120.f, 500.f}, vertices);

    CHECK(std::abs(vertices[0].x - vertices[1].x) == doctest::Approx(30.f));
    CHECK(vertices[0].y == doctest::Approx(vertices[1].y));
    CHECK(vertices[0].u == doctest::Approx(1.f));
    CHECK(vertices[RibbonVertexCount - 1].u == doctest::Approx(3.f));
    CHECK(vertices[0].v != vertices[1].v);
    CHECK(vertices[RibbonVertexCount - 1].y == doctest::Approx(240.f));
}

TEST_CASE("Skill visuals: a jittered ribbon keeps its ends and the same seed gives the same ray [render][skills]")
{
    auto first = StraightWay();
    auto second = StraightWay();
    JitterRibbon(first, 15.f, 7);
    JitterRibbon(second, 15.f, 7);

    CHECK(first == second);
    CHECK(first.front() == StraightWay().front());
    CHECK(first.back() == StraightWay().back());
    CHECK(first != StraightWay());
    for (const RibbonPoint& point : first)
    {
        CHECK(std::abs(point[0]) <= 15.f);
    }
}

TEST_CASE("Skill visuals: a part that pulses appears as often as it says, with breaks between [render][skills]")
{
    CHECK(PulseAt(0, 0.3) == doctest::Approx(1.0));
    CHECK(PulseAt(1, 0.5) == doctest::Approx(1.0));
    // Three times in five equal pieces of its life: on, off, on, off, on.
    CHECK(PulseAt(3, 0.1) == doctest::Approx(1.0));
    CHECK(PulseAt(3, 0.3) == doctest::Approx(0.0));
    CHECK(PulseAt(3, 0.5) == doctest::Approx(1.0));
    CHECK(PulseAt(3, 0.7) == doctest::Approx(0.0));
    CHECK(PulseAt(3, 0.9) == doctest::Approx(1.0));
}

TEST_CASE("Skill visuals: a fixed ribbon is as wide as it says along its side, level to its way [render][skills]")
{
    const auto points = StraightWay();
    const RibbonPoint side = LevelSide(points);
    CHECK(std::abs(side[0]) == doctest::Approx(1.f));
    CHECK(side[1] == doctest::Approx(0.f));
    CHECK(side[2] == doctest::Approx(0.f));

    std::array<mu::Vertex3D, RibbonVertexCount> vertices{};
    BuildFixedRibbon(points, {30.f, 0.f, 1.f, 0xffffffffu}, {0.f, 0.f, 1.f}, vertices);
    CHECK(std::abs(vertices[0].z - vertices[1].z) == doctest::Approx(30.f));
    CHECK(vertices[0].x == doctest::Approx(vertices[1].x));
}
