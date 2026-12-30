#include "stdafx.h"
#include "GameLogic/Automation/PadSlots.h"

#include <algorithm>

namespace GameLogic::Automation
{
void PadSlots::Assign(int slot, ActionSkillType skill)
{
    if (!IsValid(slot) || m_slots[slot].skill == skill)
        return;
    m_slots[slot] = {};
    m_slots[slot].skill = skill;
}

ActionSkillType PadSlots::Skill(int slot) const
{
    return IsValid(slot) ? m_slots[slot].skill : AT_SKILL_UNDEFINED;
}

void PadSlots::SetHeld(int slot, bool held)
{
    if (!IsValid(slot))
        return;
    if (held && !m_slots[slot].held)
        m_slots[slot].tapLeft = TapSeconds;
    m_slots[slot].held = held;
}

void PadSlots::SetAuto(int slot, bool on)
{
    if (IsValid(slot))
        m_slots[slot].repeats = on;
}

bool PadSlots::IsAuto(int slot) const
{
    return IsValid(slot) && m_slots[slot].repeats;
}

void PadSlots::ReleaseAll()
{
    for (Slot& slot : m_slots)
    {
        slot.held = false;
        slot.repeats = false;
        slot.tapLeft = 0.f;
    }
}

void PadSlots::Advance(float seconds)
{
    for (Slot& slot : m_slots)
    {
        slot.tapLeft = std::max(0.f, slot.tapLeft - seconds);
        slot.restLeft = std::max(0.f, slot.restLeft - seconds);
    }
}

bool PadSlots::IsPressed() const
{
    return std::ranges::any_of(m_slots, &Slot::Pressed);
}

int PadSlots::Next(bool allowAuto, const Ready& ready) const
{
    const bool pressed = IsPressed();
    if (!pressed && !allowAuto)
        return None;

    for (int turn = 1; turn <= Count; ++turn)
    {
        const int index = (m_last + turn) % Count;
        const Slot& slot = m_slots[index];
        const bool asked = pressed ? slot.Pressed() : slot.repeats;
        if (asked && slot.restLeft <= 0.f && ready(index))
            return index;
    }
    return None;
}

void PadSlots::Done(int slot)
{
    if (!IsValid(slot))
        return;
    m_slots[slot].tapLeft = 0.f;
    m_last = slot;
}

void PadSlots::Rest(int slot, float seconds)
{
    if (IsValid(slot))
        m_slots[slot].restLeft = seconds;
}
} // namespace GameLogic::Automation
