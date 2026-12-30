#pragma once

#include "GameLogic/Automation/PadSlots.h"

#include <vector>

struct CHARACTER;

namespace GameLogic::Automation
{
// Plays the hero from a touch pad: a stick that walks and PadSlots that attack. It picks the target itself, the
// nearest monster (never a player), and acts through the automation's own attack, cast and pick-up. Idle until
// something sets it, so it costs nothing where there is no pad.
class PadController
{
public:
    // The stick, each axis -1..1 as the camera looks; 0, 0 when let go.
    void SetStick(float forward, float strafe);
    [[nodiscard]] PadSlots& Slots()
    {
        return m_slots;
    }
    // Walks to the drop in that slot of Items and picks it up.
    void PickUp(int itemIndex);
    void ReleaseAll();

    // Once a frame, before the hero moves.
    void Update(float seconds);

    // The living monster the pad fights, or null.
    [[nodiscard]] const CHARACTER* Target() const;

private:
    // A monster no path reaches, passed over until then.
    struct Unreachable
    {
        int key = 0;
        float secondsLeft = 0.f;
    };

    [[nodiscard]] bool IsStickHeld() const;
    void Advance(float seconds);
    void ContinuePickUp();
    // Both answer whether the hero stands still for it, against the stick.
    bool Fight();
    bool Attack(int slot);
    void Support(int slot);
    bool SelectTarget();
    void AttackTarget(int slot, ActionSkillType skill, float range);
    void PassOverTarget();

    PadSlots m_slots;
    float m_forward = 0.f;
    float m_strafe = 0.f;
    int m_targetKey = -1;
    std::vector<Unreachable> m_unreachable;
    int m_pickUpItem = -1;
    float m_pickUpSecondsLeft = 0.f;
};

// The hero's pad.
PadController& Pad();
} // namespace GameLogic::Automation
