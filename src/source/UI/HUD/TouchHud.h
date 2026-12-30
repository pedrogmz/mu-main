#pragma once

#include "UI/Core/UiExtension.h"

namespace UI::Hud
{
// While on, something outside the client draws the play screen's controls for fingers (the web page's touch layer):
// the client's own HUD and target bar are hidden, and what needs a mouse finds its other way in.
class TouchHud final : public mu::ui::UiExtension
{
public:
    static TouchHud& Instance();

    void SetEnabled(bool enabled);
    [[nodiscard]] bool IsEnabled() const
    {
        return m_enabled;
    }

    void AdjustPointerCapabilities(mu::ui::PointerCapabilities& capabilities) const override;
    [[nodiscard]] bool ShowsHoverHints() const override
    {
        return false;
    }
    [[nodiscard]] bool ShowsSelectedMonsterName() const override
    {
        return false;
    }
    [[nodiscard]] bool ShowsPlayHud() const override
    {
        return false;
    }
    [[nodiscard]] bool FocusesFilledInLogin() const override
    {
        return false;
    }

private:
    bool m_enabled = false;
};
} // namespace UI::Hud
