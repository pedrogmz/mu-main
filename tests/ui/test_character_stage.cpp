#include <doctest.h>

#include "Network/Server/CharacterListLayout.h"
#include "Scenes/CharacterSlotPlaces.h"
#include "Scenes/CharacterStageFraming.h"

#include <array>
#include <cmath>
#include <utility>

using namespace Scenes::CharacterStage;

namespace
{
constexpr float kPitchDown = 5.5f;
constexpr float kFov = 30.5f;

// The fraction of the screen's height at which a point appears, `height` over the ground
// and `reach` in front of the character's middle.
float ScreenFraction(const CameraPlace& camera, float height, float reach)
{
    constexpr float kDegreesPerRadian = 180.0f / 3.14159265358979323846f;
    const float down = std::atan((camera.height - height) / (camera.distance - reach)) * kDegreesPerRadian;
    const float offset =
        std::tan((down - kPitchDown) / kDegreesPerRadian) / std::tan(kFov * 0.5f / kDegreesPerRadian);
    return (offset + 1.0f) * 0.5f;
}
} // namespace

TEST_CASE("the stage's camera puts the character's head and feet where the framing says [scenes][character-stage]")
{
    for (const auto& [height, scale] : {std::pair{890.0f, 1.0f}, {1080.0f, 1.213f}, {600.0f, 0.8f}, {390.0f, 0.8f}})
    {
        CAPTURE(height);
        const Framing framing = FrameForWindow(height, scale);
        CHECK(framing.head > 0.0f);
        CHECK(framing.head < framing.feet);
        CHECK(framing.feet < 1.0f);

        for (const CharacterExtent& extent : {ExtentOf(false, false), ExtentOf(false, true), ExtentOf(true, true)})
        {
            CAPTURE(extent.height);
            const CameraPlace camera = PlaceCamera(framing, extent, kPitchDown, kFov);
            CHECK(camera.distance > extent.reach);
            CHECK(ScreenFraction(camera, 0.0f, extent.reach) == doctest::Approx(framing.feet));
            CHECK(ScreenFraction(camera, extent.height, 0.0f) == doctest::Approx(framing.head));
        }
    }
}

TEST_CASE("the stage's camera stands back for wings, and further for a mount [scenes][character-stage]")
{
    const Framing framing = FrameForWindow(890.0f, 1.0f);
    const auto distanceOf = [&](bool isMounted, bool hasWings)
    { return PlaceCamera(framing, ExtentOf(isMounted, hasWings), kPitchDown, kFov).distance; };
    CHECK(distanceOf(false, true) > distanceOf(false, false));
    CHECK(distanceOf(true, false) > distanceOf(false, true));
}

TEST_CASE("the first five character slots keep the original's places and later ones have their own [scenes]")
{
    CHECK(Scenes::PlaceOfCharacterSlot(0).x == doctest::Approx(8008.0f));
    CHECK(Scenes::PlaceOfCharacterSlot(0).y == doctest::Approx(18885.0f));

    for (int slot = 0; slot < 10; ++slot)
    {
        for (int other = slot + 1; other < 10; ++other)
        {
            const Scenes::CharacterSlotPlace a = Scenes::PlaceOfCharacterSlot(slot);
            const Scenes::CharacterSlotPlace b = Scenes::PlaceOfCharacterSlot(other);
            CAPTURE(slot);
            CAPTURE(other);
            CHECK(std::hypot(a.x - b.x, a.y - b.y) > 50.0f);
        }
    }
}

TEST_CASE("a character list is read with a one-byte size and with a two-byte size [network][character-list]")
{
    constexpr int kHeaderSize = 8;
    constexpr int kCountOffset = 6;
    constexpr int kEntrySize = 44;

    SUBCASE("five characters")
    {
        const std::array<BYTE, kHeaderSize> packet{0xC1, kHeaderSize + 5 * kEntrySize, 0xF3, 0x00, 0, 0, 5, 0};
        const auto layout = Network::Server::ReadCharacterListLayout(packet.data(), kHeaderSize, kCountOffset);
        CHECK(layout.headerShift == 0);
        CHECK(layout.firstEntry == kHeaderSize);
        CHECK(layout.entryCount == 5);
        CHECK(layout.entrySize == kEntrySize);
    }

    SUBCASE("ten characters, which do not fit a one-byte size")
    {
        constexpr int kSize = kHeaderSize + 1 + 10 * kEntrySize;
        const std::array<BYTE, kHeaderSize + 1> packet{0xC2, kSize >> 8, kSize & 0xFF, 0xF3, 0x00, 0, 0, 10, 0};
        const auto layout = Network::Server::ReadCharacterListLayout(packet.data(), kHeaderSize, kCountOffset);
        CHECK(layout.headerShift == 1);
        CHECK(layout.firstEntry == kHeaderSize + 1);
        CHECK(layout.entryCount == 10);
        CHECK(layout.entrySize == kEntrySize);
    }

    SUBCASE("an account without characters")
    {
        const std::array<BYTE, kHeaderSize> packet{0xC1, kHeaderSize, 0xF3, 0x00, 0, 0, 0, 0};
        const auto layout = Network::Server::ReadCharacterListLayout(packet.data(), kHeaderSize, kCountOffset);
        CHECK(layout.entryCount == 0);
    }
}
