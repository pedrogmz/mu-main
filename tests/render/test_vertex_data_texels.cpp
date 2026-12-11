#include <doctest.h>

#include "Render/Renderer/VertexDataTexels.h"

namespace
{
bool SameRegion(const Render::TexelRegion& actual, const Render::TexelRegion& expected)
{
    return actual.x == expected.x && actual.y == expected.y && actual.width == expected.width &&
           actual.height == expected.height && actual.firstTexel == expected.firstTexel;
}
} // namespace

TEST_CASE("an empty range or texture gives no regions [render][vertex_data_texels]")
{
    Render::TexelRegions regions{};
    CHECK(Render::SplitTexelRange(5u, 0u, 8u, regions) == 0u);
    CHECK(Render::SplitTexelRange(5u, 3u, 0u, regions) == 0u);
}

TEST_CASE("a range inside one row is one region [render][vertex_data_texels]")
{
    Render::TexelRegions regions{};
    REQUIRE(Render::SplitTexelRange(10u, 4u, 8u, regions) == 1u);
    CHECK(SameRegion(regions[0], {2u, 1u, 4u, 1u, 10u}));
}

TEST_CASE("whole rows from a row start are one region [render][vertex_data_texels]")
{
    Render::TexelRegions regions{};
    REQUIRE(Render::SplitTexelRange(0u, 24u, 8u, regions) == 1u);
    CHECK(SameRegion(regions[0], {0u, 0u, 8u, 3u, 0u}));
}

TEST_CASE("a range across rows splits into the first row's rest, full rows and the last row's start "
          "[render][vertex_data_texels]")
{
    Render::TexelRegions regions{};
    REQUIRE(Render::SplitTexelRange(5u, 22u, 8u, regions) == 3u);
    CHECK(SameRegion(regions[0], {5u, 0u, 3u, 1u, 5u}));
    CHECK(SameRegion(regions[1], {0u, 1u, 8u, 2u, 8u}));
    CHECK(SameRegion(regions[2], {0u, 3u, 3u, 1u, 24u}));
}

TEST_CASE("a range ending at a row end has no last partial row [render][vertex_data_texels]")
{
    Render::TexelRegions regions{};
    REQUIRE(Render::SplitTexelRange(6u, 10u, 8u, regions) == 2u);
    CHECK(SameRegion(regions[0], {6u, 0u, 2u, 1u, 6u}));
    CHECK(SameRegion(regions[1], {0u, 1u, 8u, 1u, 8u}));
}

TEST_CASE("the regions cover every texel of the range exactly once [render][vertex_data_texels]")
{
    constexpr std::uint32_t width = 7u;
    for (std::uint32_t first = 0u; first < 3u * width; ++first)
    {
        for (std::uint32_t count = 1u; count < 4u * width; ++count)
        {
            Render::TexelRegions regions{};
            const std::size_t filled = Render::SplitTexelRange(first, count, width, regions);
            std::uint32_t next = first;
            for (std::size_t i = 0u; i < filled; ++i)
            {
                const Render::TexelRegion& region = regions[i];
                CHECK(region.firstTexel == next);
                CHECK(region.y * width + region.x == region.firstTexel);
                CHECK(region.x + region.width <= width);
                CHECK((region.height == 1u || region.x == 0u));
                next += region.width * region.height;
            }
            CHECK(next == first + count);
        }
    }
}

TEST_CASE("rows round up to hold every texel [render][vertex_data_texels]")
{
    CHECK(Render::TexelRows(0u, 8u) == 0u);
    CHECK(Render::TexelRows(8u, 8u) == 1u);
    CHECK(Render::TexelRows(9u, 8u) == 2u);
    CHECK(Render::TexelRows(5u, 0u) == 0u);
    // TerrainHeightGrid: 65536 heights and 2048 wall words.
    CHECK(Render::TexelRows(65536u + 2048u, Render::kTerrainTexelsWidth) == 264u);
}
