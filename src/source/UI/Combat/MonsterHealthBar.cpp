#include "UI/Combat/MonsterHealthBar.h"

#include <algorithm>
#include <cmath>

bool UI::Combat::HealthBar::ShouldRenderSelected(float healthStatus)
{
    return healthStatus != 0.0f;
}

float UI::Combat::HealthBar::ShownHealth(float healthStatus)
{
    return healthStatus < 0.0f ? 1.0f : std::min(healthStatus, 1.0f);
}

int UI::Combat::HealthBar::ShownPercent(float health)
{
    // The server counts in 1/250ths, so a step is 0.4 %: the slack only absorbs float noise.
    constexpr float RoundingSlack = 0.01f;
    return static_cast<int>(std::ceil(health * 100.0f - RoundingSlack));
}
