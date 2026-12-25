#pragma once

#include "UI/Combat/HealthTrail.h"
#include "UI/HUD/TargetBarRmlModel.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <cstdint>
#include <string>

class CHARACTER;

namespace UI::Hud
{
// The name and health of the monster under the cursor, in the look of a theme that asks for it (TargetBar=1 in its
// theme.ini); the other themes keep the original's name and segmented bar (CNameWindow::RenderName()).
class TargetBar
{
public:
    // Once a frame, with the monster to show; null hides the bar.
    void Sync(const CHARACTER* monster);
    // Whether the bar takes the place of the original's this frame.
    bool ReplacesOriginal() const;
    void Hide();
    void Release();

private:
    void BindModel(Rml::DataModelConstructor& c, TargetBarRmlModel& model);
    void ShowTarget(const CHARACTER& monster, float health);
    float SecondsSinceLastSync();

    UI::RmlBridge::ThemedView<TargetBarRmlModel> m_View{
        "target_bar", [this](Rml::DataModelConstructor& c, TargetBarRmlModel& model) { BindModel(c, model); },
        {{"Data/Interface/RmlUi/target_bar.rml"}}};
    UI::Combat::HealthTrail m_Trail;
    std::wstring m_Name;
    int m_Key = NoTarget;
    int m_MonsterNumber = NoTarget;
    std::uint32_t m_LastSyncMs = 0;

    static constexpr int NoTarget = -1;
};
} // namespace UI::Hud
