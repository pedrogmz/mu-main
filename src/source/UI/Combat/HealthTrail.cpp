#include "UI/Combat/HealthTrail.h"

#include <algorithm>

namespace UI::Combat
{
namespace
{
constexpr float WaitAfterHitSeconds = 0.35f;
// The share of the full bar the trail loses a second.
constexpr float ShrinkPerSecond = 0.5f;
} // namespace

void HealthTrail::Reset(float health)
{
    m_End = health;
    m_WaitSeconds = WaitAfterHitSeconds;
}

float HealthTrail::Update(float health, float seconds)
{
    if (health >= m_End)
    {
        Reset(health);
        return m_End;
    }
    if (m_WaitSeconds > 0.0f)
    {
        m_WaitSeconds -= seconds;
        return m_End;
    }
    m_End = std::max(health, m_End - seconds * ShrinkPerSecond);
    return m_End;
}
} // namespace UI::Combat
