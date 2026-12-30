#include "stdafx.h"
#include "GameLogic/Automation/PadController.h"

#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Engine/Object/Movement/WasdWalk.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "GameLogic/Automation/Attack.h"
#include "GameLogic/Automation/AttackSkillRotation.h"
#include "GameLogic/Automation/Movement.h"
#include "GameLogic/Automation/Nearby.h"
#include "GameLogic/Automation/Pickup.h"
#include "GameLogic/Automation/Skill.h"
#include "GameLogic/Skills/SkillManager.h"
#include "MUHelper/MuHelper.h"

#include <algorithm>

namespace GameLogic::Automation
{
namespace
{
// How far a target is looked for, and how far the walk to it may go: about what a phone's screen shows.
constexpr float SightTiles = 9.f;
constexpr int HuntingTiles = 9;
constexpr float UnreachableSeconds = 3.f;
// After an attempt that did nothing (no mana, no arrows, a safe zone).
constexpr float RefusedRestSeconds = 0.5f;
// A buff or a heal left on AUTO is cast again this often.
constexpr float SupportRepeatSeconds = 20.f;
constexpr float PickUpSeconds = 4.f;
constexpr int PickUpTiles = 6;

// SKILL_ATTRIBUTE::TypeSkill, by Skills.json's "type".
constexpr BYTE BuffSkillType = 1;
constexpr BYTE FriendlySkillType = 3;

bool IsSupportSkill(ActionSkillType skill)
{
    if (skill == AT_SKILL_UNDEFINED || g_SkillDatabase.Find(skill) == nullptr)
        return false;
    const BYTE type = g_SkillDatabase.Get(skill).TypeSkill;
    return type == BuffSkillType || type == FriendlySkillType;
}

bool CanAct()
{
    return Hero != nullptr && Hero->Object.Live && Hero->Dead == 0 && !MUHelper::g_MuHelper.IsActive();
}
} // namespace

void PadController::SetStick(float forward, float strafe)
{
    m_forward = std::clamp(forward, -1.f, 1.f);
    m_strafe = std::clamp(strafe, -1.f, 1.f);
}

bool PadController::IsStickHeld() const
{
    return m_forward != 0.f || m_strafe != 0.f;
}

void PadController::PickUp(int itemIndex)
{
    m_pickUpItem = itemIndex;
    m_pickUpSecondsLeft = PickUpSeconds;
}

void PadController::ReleaseAll()
{
    SetStick(0.f, 0.f);
    m_slots.ReleaseAll();
    m_targetKey = -1;
    m_pickUpItem = NothingNearby;
}

void PadController::Update(float seconds)
{
    Advance(seconds);

    bool standsStill = false;
    if (CanAct())
    {
        ContinuePickUp();
        standsStill = m_pickUpItem == NothingNearby && Fight();
    }
    Engine::Characters::SetPadWalk(standsStill ? 0.f : m_forward, standsStill ? 0.f : m_strafe);
}

void PadController::Advance(float seconds)
{
    m_slots.Advance(seconds);
    m_pickUpSecondsLeft -= seconds;
    for (Unreachable& monster : m_unreachable)
        monster.secondsLeft -= seconds;
    std::erase_if(m_unreachable, [](const Unreachable& monster) { return monster.secondsLeft <= 0.f; });
}

void PadController::ContinuePickUp()
{
    if (m_pickUpItem == NothingNearby)
        return;
    if (IsStickHeld() || m_pickUpSecondsLeft <= 0.f)
    {
        m_pickUpItem = NothingNearby;
        return;
    }
    if (IsSwingInProgress() || IsWalkInProgress())
        return;

    const PickupResult result = PickUpItem(m_pickUpItem, PickUpTiles);
    if (result != PickupResult::Approaching && result != PickupResult::Busy)
        m_pickUpItem = NothingNearby;
}

bool PadController::Fight()
{
    const bool walking = IsStickHeld();
    if (walking && !m_slots.IsPressed())
        m_targetKey = -1; // Walked away from it: the next one is whatever is near by then.

    const int slot = m_slots.Next(!walking, [this](int index) {
        const ActionSkillType skill = m_slots.Skill(index);
        return skill == AT_SKILL_UNDEFINED || IsAttackSkillAvailable(skill);
    });
    if (slot == PadSlots::None)
        return false;

    if (IsSupportSkill(m_slots.Skill(slot)))
    {
        Support(slot);
        return m_slots.IsPressed();
    }
    return Attack(slot);
}

void PadController::Support(int slot)
{
    const ActionSkillType skill = m_slots.Skill(slot);
    // A skill with a range is cast on someone, here the hero; the others only ever land on their caster.
    const bool onTarget = gSkillManager.GetSkillDistance(skill, Hero) > 0.f;
    const SkillResult result = CastSkill(skill, onTarget, Hero->Key, true, HuntingTiles);
    if (result == SkillResult::Busy)
        return;

    m_slots.Done(slot);
    m_slots.Rest(slot, result == SkillResult::Cast && m_slots.IsAuto(slot) ? SupportRepeatSeconds : RefusedRestSeconds);
}

bool PadController::Attack(int slot)
{
    if (!SelectTarget())
        return false;

    const ActionSkillType skill = m_slots.Skill(slot);
    const float range =
        skill == AT_SKILL_UNDEFINED ? EquippedAttackRange() : gSkillManager.GetSkillDistance(skill, Hero);
    // The stick closes in by itself: with it held, only what is already in reach is struck.
    const CHARACTER* target = Target();
    if (IsStickHeld() && DistanceInTiles(target->Object) > range)
        return false;

    AttackTarget(slot, skill, range);
    return true;
}

bool PadController::SelectTarget()
{
    if (const CHARACTER* current = Target(); current != nullptr && DistanceInTiles(current->Object) <= SightTiles)
        return true;

    const CHARACTER* nearest = FindNearestMonster(SightTiles, [this](const CHARACTER& monster) {
        return std::ranges::none_of(m_unreachable, [&](const Unreachable& known) { return known.key == monster.Key; });
    });
    m_targetKey = nearest != nullptr ? nearest->Key : -1;
    return nearest != nullptr;
}

const CHARACTER* PadController::Target() const
{
    if (m_targetKey == -1)
        return nullptr;
    const CHARACTER* target = FindCharacterByKey(m_targetKey);
    return target != nullptr && IsLivingMonster(*target) ? target : nullptr;
}

void PadController::AttackTarget(int slot, ActionSkillType skill, float range)
{
    if (skill == AT_SKILL_UNDEFINED)
    {
        const AttackResult result = AttackObject(m_targetKey, false, HuntingTiles);
        if (result == AttackResult::Busy || result == AttackResult::Approaching)
            return;
        if (ShouldForgetTarget(result))
            PassOverTarget();
        else if (result != AttackResult::Attacked)
            m_slots.Rest(slot, RefusedRestSeconds);
        m_slots.Done(slot);
        return;
    }

    // Aimed at the hero's own tile, such a skill never walks to its target.
    if (IsSelfPositionSkill(skill) && DistanceInTiles(Target()->Object) > range)
    {
        const OBJECT& target = Target()->Object;
        if (!IsSwingInProgress() && !IsWalkInProgress() &&
            WalkTo(static_cast<int>(target.Position[0] / TERRAIN_SCALE),
                   static_cast<int>(target.Position[1] / TERRAIN_SCALE)) == MoveResult::NoPath)
            PassOverTarget();
        return;
    }

    const SkillResult result = CastSkill(skill, true, m_targetKey, false, HuntingTiles);
    if (result == SkillResult::Busy || result == SkillResult::Approaching)
        return;
    if (result == SkillResult::Refused || result == SkillResult::NotReady)
        m_slots.Rest(slot, RefusedRestSeconds);
    else if (ShouldForgetTarget(result))
        PassOverTarget();
    m_slots.Done(slot);
}

void PadController::PassOverTarget()
{
    m_unreachable.push_back({m_targetKey, UnreachableSeconds});
    m_targetKey = -1;
}

PadController& Pad()
{
    static PadController pad;
    return pad;
}
} // namespace GameLogic::Automation
