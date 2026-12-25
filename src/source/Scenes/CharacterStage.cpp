#include "stdafx.h"
#include "CharacterStage.h"

#include "Camera/CameraConfig.h"
#include "CharacterSlotPlaces.h"
#include "CharacterStageFraming.h"
#include "Engine/Object/ZzzCharacter.h"
#include "GameLogic/Items/ItemCategories.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "SceneCommon.h"
#include "UI/RmlBridge/RmlTheme.h"
#include "UI/Scaling/UITransform.h"

#include <cmath>

extern EGameScene SceneFlag;
extern float FPS_ANIMATION_FACTOR;

namespace
{
// The slot after the account's own: no character of the list has it.
constexpr int kPreviewSlot = MAX_CHARACTERS_PER_ACCOUNT;

// The stage lies on the axis of the original's camera, where the middle one of its characters stood.
constexpr float kStageX = 8046.0f;
constexpr float kStageY = 19372.0f;
constexpr float kGroundZ = 163.0f;
// Behind the camera, inside the map: culled like anything out of view.
constexpr float kBackstageX = 11500.0f;
constexpr float kBackstageY = 18900.0f;

// Turned to the camera, a little to its side.
constexpr float kFrontFacingDegrees = 75.0f;

constexpr float kDegreesPerEighth = 45.0f;
constexpr float kDegreesPerDraggedPixel = 0.57f;
// The part of the way left to turn that a reference frame covers.
constexpr float kTurnEasing = 0.3f;

bool g_isStaged = false;
bool g_isPreviewing = false;
int g_facedSlot = -1;
float g_turnDegrees = 0.0f;
float g_turnTargetDegrees = 0.0f;

bool HoldsCharacter(int slot)
{
    return slot >= 0 && slot < MAX_CHARACTERS_PER_ACCOUNT && CharactersClient[slot].Object.Live;
}

void Place(int slot, float x, float y, float facingDegrees)
{
    OBJECT& object = CharactersClient[slot].Object;
    object.Position[0] = x;
    object.Position[1] = y;
    object.Angle[2] = facingDegrees;
}

void ReturnToOwnPlaces()
{
    Scenes::CharacterStage::HideClassPreview();
    for (int slot = 0; slot < MAX_CHARACTERS_PER_ACCOUNT; ++slot)
    {
        const Scenes::CharacterSlotPlace place = Scenes::PlaceOfCharacterSlot(slot);
        Place(slot, place.x, place.y, place.facingDegrees);
    }
}

Scenes::CharacterStage::CharacterExtent ShownExtent()
{
    const int slot = Scenes::CharacterStage::ShownSlot();
    if (slot < 0)
        return Scenes::CharacterStage::ExtentOf(false, false);

    const CHARACTER& character = CharactersClient[slot];
    return Scenes::CharacterStage::ExtentOf(GameLogic::Items::IsRideableMountModel(character.Helper.Type),
                                            character.Wing.Type != -1);
}

void FaceFront()
{
    g_turnDegrees = 0.0f;
    g_turnTargetDegrees = 0.0f;
}

void EaseTurn()
{
    const float left = g_turnTargetDegrees - g_turnDegrees;
    g_turnDegrees += left * (1.0f - std::pow(1.0f - kTurnEasing, FPS_ANIMATION_FACTOR));
}
} // namespace

namespace Scenes::CharacterStage
{
bool IsActive()
{
    return SceneFlag == CHARACTER_SCENE && UI::RmlBridge::ThemeHasCharacterStage();
}

int ShownSlot()
{
    // A new character list clears the preview along with the others.
    if (g_isPreviewing && CharactersClient[kPreviewSlot].Object.Live)
        return kPreviewSlot;
    return HoldsCharacter(SelectedHero) ? SelectedHero : -1;
}

void Update()
{
    if (!IsActive())
    {
        if (g_isStaged)
            ReturnToOwnPlaces();
        g_isStaged = false;
        return;
    }
    g_isStaged = true;

    const int shown = ShownSlot();
    if (shown != g_facedSlot)
        FaceFront();
    g_facedSlot = shown;
    EaseTurn();

    for (int slot = 0; slot <= kPreviewSlot; ++slot)
    {
        if (slot == shown)
            Place(slot, kStageX, kStageY, kFrontFacingDegrees + g_turnDegrees);
        else
            Place(slot, kBackstageX, kBackstageY, kFrontFacingDegrees);
    }
}

bool GetCamera(vec3_t position, vec3_t angle)
{
    if (!IsActive())
        return false;

    // The camera's angle 0 is -90 degrees when it looks along the ground.
    constexpr float kLevelPitch = -90.0f;
    constexpr float kRadiansPerDegree = 3.14159265358979323846f / 180.0f;
    const int width = static_cast<int>(WindowWidth);
    const int height = static_cast<int>(WindowHeight);
    const CameraConfig config = CameraConfig::ForCharacterScene();
    const float fov = HFovToVFov(config.hFov, static_cast<float>(width) / static_cast<float>(height));
    const Framing framing =
        FrameForWindow(static_cast<float>(height), UI::Scaling::SceneStageScale(width, height));
    const CameraPlace place =
        PlaceCamera(framing, ShownExtent(), CharacterSceneCamera::ANGLE_PITCH - kLevelPitch, fov);

    const float heading = CharacterSceneCamera::ANGLE_ROLL * kRadiansPerDegree;
    position[0] = kStageX - std::sin(heading) * place.distance;
    position[1] = kStageY - std::cos(heading) * place.distance;
    position[2] = kGroundZ + place.height;
    Vector(CharacterSceneCamera::ANGLE_PITCH, 0.0f, CharacterSceneCamera::ANGLE_ROLL, angle);
    return true;
}

void Turn(int eighths)
{
    g_turnTargetDegrees += kDegreesPerEighth * static_cast<float>(eighths);
}

void Drag(int pixels)
{
    const float scale = UI::Scaling::SceneStageScale(static_cast<int>(WindowWidth), static_cast<int>(WindowHeight));
    g_turnDegrees += kDegreesPerDraggedPixel * static_cast<float>(pixels) / scale;
    g_turnTargetDegrees = g_turnDegrees;
}

void SelectAnyCharacter()
{
    if (HoldsCharacter(SelectedHero))
        return;

    SelectedHero = -1;
    for (int slot = 0; slot < MAX_CHARACTERS_PER_ACCOUNT && SelectedHero < 0; ++slot)
    {
        if (HoldsCharacter(slot))
            SelectedHero = slot;
    }
}

void SelectCharacter(int slot)
{
    if (HoldsCharacter(slot))
        SelectedHero = slot;
}

void ShowClassPreview(CLASS_TYPE baseClass)
{
    if (!IsActive())
        return;

    CreateHero(kPreviewSlot, baseClass, 0, kStageX, kStageY, kFrontFacingDegrees);
    g_isPreviewing = true;
    FaceFront();
}

void HideClassPreview()
{
    if (!g_isPreviewing)
        return;

    g_isPreviewing = false;
    DeleteCharacter(kPreviewSlot);
}
} // namespace Scenes::CharacterStage
