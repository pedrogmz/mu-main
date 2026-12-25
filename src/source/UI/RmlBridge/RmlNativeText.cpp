#include "stdafx.h"
#include "RmlNativeText.h"
#include "RmlTheme.h"
#include "Scenes/CharacterStageFraming.h"
#include "UI/Scaling/UITransform.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Property.h>

namespace UI::RmlBridge
{
namespace
{
constexpr const char* kNativeTextClass = "native-text";
constexpr const char* kSceneWindowScaleClass = "scene-window-scale";
constexpr const char* kSceneBarScaleClass = "scene-bar-scale";
constexpr const char* kSceneStageScaleClass = "scene-stage-scale";
constexpr const char* kNarrowClass = "narrow";
constexpr const char* kShortClass = "short";
// In the stage's reference pixels: below it the side panels leave no room for the character between them.
constexpr float kNarrowWindowWidth = 1150.0f;

void ApplyStageScale(Rml::ElementDocument* document)
{
    const Rml::Vector2i window = document->GetContext()->GetDimensions();
    const float scale = UI::Scaling::SceneStageScale(window.x, window.y);
    document->SetProperty(Rml::PropertyId::FontSize, Rml::Property(scale, Rml::Unit::PX));
    document->SetClass(kNarrowClass, static_cast<float>(window.x) / scale < kNarrowWindowWidth);
    document->SetClass(kShortClass,
                       static_cast<float>(window.y) / scale < Scenes::CharacterStage::kShortWindowHeight);
}
} // namespace

float SceneWindowRatio(int windowWidth, int windowHeight)
{
    return ThemeUsesNativeTextSize() ? UI::Scaling::SceneWindowScale(windowWidth, windowHeight)
                                     : UI::Scaling::CompanionRatio(windowWidth, windowHeight);
}

float SceneWindowPixelRatio(int windowWidth, int windowHeight)
{
    return ThemeUsesNativeTextSize() ? UI::Scaling::SceneWindowScale(windowWidth, windowHeight) : 1.0f;
}

void ApplyNativeTextSize(Rml::ElementDocument* document)
{
    if (!document || !document->GetContext())
        return;

    if (document->IsClassSet(kSceneStageScaleClass))
    {
        ApplyStageScale(document);
        return;
    }

    if (!ThemeUsesNativeTextSize())
        return;

    const Rml::Vector2i window = document->GetContext()->GetDimensions();
    const float textPx = UI::Scaling::NativeTextPixelSize(UI::Scaling::FontRole::Normal, window.x, window.y);
    const bool sceneWindow = document->IsClassSet(kSceneWindowScaleClass);
    if (sceneWindow || document->IsClassSet(kSceneBarScaleClass))
    {
        const float rootPx = sceneWindow ? UI::Scaling::SceneWindowScale(window.x, window.y)
                                         : UI::Scaling::SceneBarScale(window.x, window.y);
        document->SetProperty(Rml::PropertyId::FontSize, Rml::Property(rootPx, Rml::Unit::PX));
        Rml::ElementList textElements;
        document->GetElementsByClassName(textElements, kNativeTextClass);
        for (Rml::Element* element : textElements)
            element->SetProperty(Rml::PropertyId::FontSize, Rml::Property(textPx, Rml::Unit::PX));
        return;
    }

    if (document->IsClassSet(kNativeTextClass))
        document->SetProperty(Rml::PropertyId::FontSize, Rml::Property(textPx, Rml::Unit::PX));
}

void ApplyNativeTextSize(Rml::Context* context)
{
    if (!context)
        return;

    for (int i = 0; i < context->GetNumDocuments(); ++i)
        ApplyNativeTextSize(context->GetDocument(i));
}
} // namespace UI::RmlBridge
