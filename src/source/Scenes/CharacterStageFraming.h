#pragma once

#include <algorithm>
#include <cmath>

// How the character stage (CharacterStage.h) frames its one character: where the feet and the top of the head
// lie on the screen, and the camera position that puts them there.
namespace Scenes::CharacterStage
{
// Fractions of the window's height, from its top.
struct Framing
{
    float head;
    float feet;
};

// A window lower than this, in the stage's reference pixels (UI::Scaling::SceneStageScale()), is short: a phone
// held sideways. The interface folds up there, so the character takes more of the height.
constexpr float kShortWindowHeight = 620.0f;

inline Framing FrameForWindow(float windowHeight, float interfaceScale)
{
    constexpr float kReferenceHeight = 890.0f;
    // The feet stand just behind the top edge of the Enter World button.
    constexpr float kFeetMargin = 77.0f;
    constexpr float kFeetMarginShort = 70.0f;
    constexpr float kHeadFraction = 0.225f;
    constexpr float kHeadLiftPerMissingPixel = 0.2f;
    constexpr float kMinimumHeadMargin = 24.0f;

    const float height = windowHeight / interfaceScale;
    const float feet = height - (height < kShortWindowHeight ? kFeetMarginShort : kFeetMargin);
    const float head = std::max(kMinimumHeadMargin, height * kHeadFraction -
                                                        std::max(0.0f, kReferenceHeight - height) *
                                                            kHeadLiftPerMissingPixel);
    return {head / height, feet / height};
}

// The camera's distance to the character along the ground, and its height over the ground.
struct CameraPlace
{
    float distance;
    float height;
};

// The room a character takes on the stage, in world units: how tall it is, and how far its nearest foot stands
// in front of its middle, towards the camera.
struct CharacterExtent
{
    float height;
    float reach;
};

// Wings rise over the head, and a mount lifts its rider and steps forward.
constexpr CharacterExtent ExtentOf(bool isMounted, bool hasWings)
{
    constexpr CharacterExtent kOnFoot{245.0f, 0.0f};
    constexpr CharacterExtent kWinged{300.0f, 0.0f};
    constexpr CharacterExtent kMounted{400.0f, 130.0f};
    if (isMounted)
        return kMounted;
    return hasWings ? kWinged : kOnFoot;
}

// The place from which a character of that `extent` spans `framing`, for a camera that looks
// `pitchDownDegrees` below the horizon with a vertical field of view of `verticalFovDegrees`.
//
// A point at fraction f of the screen's height lies pitch + atan((2f - 1) * tan(fov / 2)) below the horizon. The
// feet are height = (distance - extent.reach) * tan(feet angle) below the camera, and the head height -
// extent.height = distance * tan(head angle); the difference of the two gives the distance.
inline CameraPlace PlaceCamera(const Framing& framing, const CharacterExtent& extent, float pitchDownDegrees,
                               float verticalFovDegrees)
{
    constexpr float kRadiansPerDegree = 3.14159265358979323846f / 180.0f;
    const float halfFovTangent = std::tan(verticalFovDegrees * 0.5f * kRadiansPerDegree);
    const auto slopeAt = [&](float fraction)
    { return std::tan(pitchDownDegrees * kRadiansPerDegree + std::atan((2.0f * fraction - 1.0f) * halfFovTangent)); };

    const float feetSlope = slopeAt(framing.feet);
    const float distance = (extent.height + extent.reach * feetSlope) / (feetSlope - slopeAt(framing.head));
    return {distance, (distance - extent.reach) * feetSlope};
}
} // namespace Scenes::CharacterStage
