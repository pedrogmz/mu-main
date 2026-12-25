#pragma once

namespace UI::Combat::HealthBar
{
    bool ShouldRenderSelected(float healthStatus);
    // The health to draw, 0 to 1: a full bar while the server has not told it (a negative status).
    float ShownHealth(float healthStatus);
    // That health in whole percent, rounded up so a living monster never shows 0.
    int ShownPercent(float health);
}
