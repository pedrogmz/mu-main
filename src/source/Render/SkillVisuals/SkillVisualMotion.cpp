#include "stdafx.h"

#include "SkillVisualMotion.h"

#include <algorithm>
#include <cmath>

namespace Render::SkillVisuals
{
namespace
{
constexpr double GameFramesPerSecond = 25.0;
constexpr double Pi = 3.14159265358979323846;
} // namespace

double SecondsAtFirstSpeed(double seconds, double speedUp)
{
    if (speedUp == 1.0)
    {
        return seconds;
    }
    return (std::pow(speedUp, seconds * GameFramesPerSecond) - 1.0) / (speedUp - 1.0) / GameFramesPerSecond;
}

double SecondsToCover(double distance, double speed, double speedUp, double longest)
{
    if (speed <= 0.0)
    {
        return 0.0;
    }
    const double atFirstSpeed = distance / speed;
    if (speedUp == 1.0)
    {
        return std::min(atFirstSpeed, longest);
    }
    const double growth = 1.0 + atFirstSpeed * GameFramesPerSecond * (speedUp - 1.0);
    if (growth <= 0.0)
    {
        return longest;
    }
    return std::min(std::log(growth) / std::log(speedUp) / GameFramesPerSecond, longest);
}

double PulseAt(int pulses, double t)
{
    if (pulses <= 0)
    {
        return 1.0;
    }
    return std::max(0.0, std::sin((2.0 * pulses - 1.0) * Pi * t));
}
} // namespace Render::SkillVisuals
