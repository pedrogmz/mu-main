#pragma once

namespace UI::Combat
{
// The part of a health bar that was just lost: it stays for a moment after a hit, then shrinks to the health left.
class HealthTrail
{
public:
    // Starts over at `health` (0 to 1), for another target.
    void Reset(float health);
    // Moves the trail on by `seconds` towards `health` and returns where it ends, never below `health`. Hits while
    // it waits or shrinks don't make it wait again, so steady attacks can't hold it still.
    float Update(float health, float seconds);

private:
    float m_End = 1.0f;
    float m_WaitSeconds = 0.0f;
};
} // namespace UI::Combat
