#pragma once

#include "Core/Globals/_enum.h"

#include <array>
#include <functional>

namespace GameLogic::Automation
{
// The attack buttons of a touch pad: what each one does, whether it is held or repeats by itself, and whose turn it
// is. No game state in here; PadController acts on what it answers.
class PadSlots
{
public:
    // The attack button and the two skill buttons.
    static constexpr int Count = 3;
    static constexpr int None = -1;
    // How long a tap keeps asking for its one action: a finger can be down for less than a frame, or while the last
    // swing still plays.
    static constexpr float TapSeconds = 0.6f;

    using Ready = std::function<bool(int slot)>;

    // AT_SKILL_UNDEFINED is the plain attack.
    void Assign(int slot, ActionSkillType skill);
    [[nodiscard]] ActionSkillType Skill(int slot) const;

    void SetHeld(int slot, bool held);
    void SetAuto(int slot, bool on);
    [[nodiscard]] bool IsAuto(int slot) const;
    // Lets go of every button; the ones that repeat by themselves too.
    void ReleaseAll();

    void Advance(float seconds);

    // Whether a finger asks for an action (held or just tapped).
    [[nodiscard]] bool IsPressed() const;
    // The slot to act on now, or None. Pressed slots come before the ones that repeat by themselves, which are left
    // out without `allowAuto`; several at once take turns, and `ready` passes over one on cooldown.
    [[nodiscard]] int Next(bool allowAuto, const Ready& ready) const;
    // The slot acted: a tap is done with, and the next turn is another slot's.
    void Done(int slot);
    // The slot rests this long before Next answers it again.
    void Rest(int slot, float seconds);

private:
    struct Slot
    {
        ActionSkillType skill = AT_SKILL_UNDEFINED;
        bool held = false;
        bool repeats = false;
        float tapLeft = 0.f;
        float restLeft = 0.f;

        [[nodiscard]] bool Pressed() const
        {
            return held || tapLeft > 0.f;
        }
    };

    [[nodiscard]] static bool IsValid(int slot)
    {
        return slot >= 0 && slot < Count;
    }

    std::array<Slot, Count> m_slots;
    int m_last = Count - 1;
};
} // namespace GameLogic::Automation
