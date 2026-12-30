#include "stdafx.h"
#include "doctest.h"

#include "GameLogic/Automation/PadSlots.h"

using GameLogic::Automation::PadSlots;

namespace
{
constexpr float Frame = 0.04f;

bool AnyReady(int)
{
    return true;
}
} // namespace

TEST_CASE("Pad slots: nothing pressed is nothing to do")
{
    PadSlots slots;
    CHECK(slots.Next(true, AnyReady) == PadSlots::None);
}

TEST_CASE("Pad slots: a tap shorter than a frame still acts, once")
{
    PadSlots slots;
    slots.SetHeld(1, true);
    slots.SetHeld(1, false);
    slots.Advance(Frame);
    CHECK(slots.Next(true, AnyReady) == 1);
    slots.Done(1);
    CHECK(slots.Next(true, AnyReady) == PadSlots::None);
}

TEST_CASE("Pad slots: a tap nothing answered is forgotten")
{
    PadSlots slots;
    slots.SetHeld(0, true);
    slots.SetHeld(0, false);
    slots.Advance(PadSlots::TapSeconds + Frame);
    CHECK_FALSE(slots.IsPressed());
}

TEST_CASE("Pad slots: a held button goes on after acting and comes before one on AUTO")
{
    PadSlots slots;
    slots.SetAuto(2, true);
    slots.SetHeld(0, true);
    CHECK(slots.Next(true, AnyReady) == 0);
    slots.Done(0);
    CHECK(slots.Next(true, AnyReady) == 0);
    slots.SetHeld(0, false);
    CHECK(slots.Next(true, AnyReady) == 2);
}

TEST_CASE("Pad slots: AUTO waits while the hero walks")
{
    PadSlots slots;
    slots.SetAuto(1, true);
    CHECK(slots.Next(false, AnyReady) == PadSlots::None);
    CHECK(slots.Next(true, AnyReady) == 1);
}

TEST_CASE("Pad slots: several on AUTO take turns, passing over one that is not ready or rests")
{
    PadSlots slots;
    slots.SetAuto(0, true);
    slots.SetAuto(1, true);
    CHECK(slots.Next(true, AnyReady) == 0);
    slots.Done(0);
    CHECK(slots.Next(true, AnyReady) == 1);
    CHECK(slots.Next(true, [](int slot) { return slot != 1; }) == 0);
    slots.Rest(1, 1.f);
    CHECK(slots.Next(true, AnyReady) == 0);
    slots.Advance(1.f);
    CHECK(slots.Next(true, AnyReady) == 1);
}

TEST_CASE("Pad slots: another skill on a button stops what the button was doing")
{
    PadSlots slots;
    slots.Assign(1, AT_SKILL_HELL_FIRE);
    slots.SetAuto(1, true);
    slots.Assign(1, AT_SKILL_HELL_FIRE);
    CHECK(slots.IsAuto(1));
    slots.Assign(1, AT_SKILL_INFERNO);
    CHECK_FALSE(slots.IsAuto(1));
    CHECK(slots.Skill(1) == AT_SKILL_INFERNO);
}

TEST_CASE("Pad slots: a button that does not exist is ignored")
{
    PadSlots slots;
    slots.SetHeld(PadSlots::Count, true);
    slots.SetAuto(-1, true);
    CHECK(slots.Next(true, AnyReady) == PadSlots::None);
}
