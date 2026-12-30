#include "stdafx.h"
#include "UI/HUD/TouchHud.h"

namespace UI::Hud
{
TouchHud& TouchHud::Instance()
{
    static TouchHud instance;
    return instance;
}

void TouchHud::SetEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    if (enabled)
        mu::ui::RegisterUiExtension(this);
    else
        mu::ui::UnregisterUiExtension(this);
}

void TouchHud::AdjustPointerCapabilities(mu::ui::PointerCapabilities& capabilities) const
{
    capabilities.secondaryButton = false;
    capabilities.cursor = false;
}
} // namespace UI::Hud
