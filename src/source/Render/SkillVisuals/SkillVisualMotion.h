#pragma once

// How far the parts of the skill visuals get in a time, and when they get somewhere (docs/skill-data.md "Skill
// visuals": speed and speedUp).
namespace Render::SkillVisuals
{
// How many seconds at the first speed cover the way of `seconds` with a speed that grows `speedUp` times each game
// frame (25 per second); the same number of seconds for a `speedUp` of 1.
double SecondsAtFirstSpeed(double seconds, double speedUp);

// How many seconds a way of `distance` units takes at `speed` units per second that grows `speedUp` times each game
// frame. 0 without a speed, and `longest` at the most, also when a speed that shrinks never gets there.
double SecondsToCover(double distance, double speed, double speedUp, double longest);

// How much of a part that appears `pulses` times shows at `t` (0 to 1) of its life: from 0 to 1 and back each time, with a
// break as long as it between two times; 1 without pulses.
double PulseAt(int pulses, double t);
} // namespace Render::SkillVisuals
