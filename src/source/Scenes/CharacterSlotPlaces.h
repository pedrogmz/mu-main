#pragma once

#include <array>

namespace Scenes
{
// Where a slot's character stands in the character selection scene, and the way it faces.
struct CharacterSlotPlace
{
    float x;
    float y;
    float facingDegrees;
};

// The original's five places, in an arc in front of the camera. Slots past the fifth stand in further arcs
// behind it. A theme with a character stage (CharacterStage.h) shows one character in a place of its own instead.
constexpr CharacterSlotPlace PlaceOfCharacterSlot(int slot)
{
    constexpr std::array<CharacterSlotPlace, 5> kOriginalPlaces{{
        {8008.0f, 18885.0f, 115.0f},
        {7986.0f, 19145.0f, 90.0f},
        {8046.0f, 19400.0f, 75.0f},
        {8133.0f, 19645.0f, 60.0f},
        {8282.0f, 19845.0f, 35.0f},
    }};
    constexpr int kPlacesPerArc = static_cast<int>(kOriginalPlaces.size());
    constexpr float kArcDistance = 200.0f;

    CharacterSlotPlace place = kOriginalPlaces[slot % kPlacesPerArc];
    place.x -= kArcDistance * static_cast<float>(slot / kPlacesPerArc);
    return place;
}
} // namespace Scenes
