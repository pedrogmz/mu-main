#include "stdafx.h"

#include "SkillVisualMotion.h"

#include <algorithm>
#include <cmath>

namespace Render::SkillVisuals
{
namespace
{
constexpr double GameFramesPerSecond = 25.0;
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
} // namespace Render::SkillVisuals
