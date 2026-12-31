#include "stdafx.h"
#include "GameLogic/Combat/SkillExecution.h"
#include "GameLogic/Combat/ClassAttack.h"
#include "GameLogic/Combat/CombatTarget.h"
#include "GameLogic/Combat/SkillCast.h" // per-class executors this dispatches to
#include "Character/CharacterManager.h"   // gCharacterManager
#include "Data/GameData/SkillData/SkillDatabase.h"

// Includes mirror ZzzInterface.cpp, the unit this was extracted from.
#include "Core/Platform/Imm.h"
#include "UI/Core/UIManager.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Render/Models/ZzzBMD.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/PlayerActionState.h"
#include "Render/Textures/ZzzTexture.h"
#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/ZzzInterface.h"
#include "GameLogic/Combat/ClassAttack.h"
#include "GameLogic/Combat/CombatTarget.h"
#include "GameLogic/Combat/SkillCast.h"
#include "Core/Input/ImeInput.h"
#include "Engine/Object/ZzzInventory.h"
#include "Engine/Object/ZzzOpenData.h"
#include "Render/Effects/ZzzEffect.h"
#include "Scenes/SceneCore.h"
#include "Engine/Pathing/ZzzPath.h"
#include "Audio/DSPlaySound.h"
#include "I18N/All.h"
#include "GameLogic/Events/MatchEvent.h"
#include "GameLogic/Items/PersonalShopTitleImp.h"
#include "GameLogic/Quests/CSQuest.h"
#include "GameLogic/Items/CSItemOption.h"
#include "GameLogic/NPCs/npcBreeder.h"
#include "GameLogic/Pets/GIPetManager.h"
#include "Character/CSParts.h"
#include "UI/HUD/UIMapName.h"	// rozy
#include "GameLogic/Events/Cinematic/CDirection.h"
#include "World/MapInfra/MapManager.h"
#include "GameLogic/Events/Event.h"
#include "UI/Core/WindowSystem.h"
#include "GameLogic/Events/w_CursedTemple.h"
#include "GameLogic/Social/PartyManager.h"
#include "UI/Dialogs/CommonMessageBox.h"
#include "GameLogic/Skills/SummonSystem.h"
#include "GameLogic/Skills/SkillManager.h"
#include "World/MapInfra/w_MapHeaders.h"
#include "GameLogic/Combat/DuelMgr.h"
#include "GameLogic/Items/ChangeRingManager.h"
#include "UI/HUD/GensRanking.h"
#include "GameLogic/Items/ItemCategories.h"
#include "GameLogic/Items/ItemRarities.h"

// File-scope state still owned by ZzzInterface.cpp (no shared header yet).
extern MovementSkill g_MovementSkill;
extern int SelectedCharacter, SelectedNpc, SelectedItem, SelectedOperate;
extern int Attacking, ActionTarget;
extern int TargetX, TargetY, TargetType, TargetNpc;
extern float TargetAngle;
extern bool EnableFastInput;
extern int MouseUpdateTime, MouseUpdateTimeMax;
extern int g_iFollowCharacter;

namespace GameLogic::Combat
{
bool CanExecuteSkill(CHARACTER* c, ActionSkillType Skill, float Distance)
{
    OBJECT* o = &c->Object;

    if (c->Dead > 0)
    {
        return false;
    }

    if (c->SafeZone)
    {
        if ((gMapManager.InBloodCastle() == true) || gMapManager.InChaosCastle() == true)
        {
            if (Skill != AT_SKILL_HEALING && Skill != AT_SKILL_HEALING_STR && Skill != AT_SKILL_DEFENSE &&
                Skill != AT_SKILL_DEFENSE_STR && Skill != AT_SKILL_DEFENSE_MASTERY && Skill != AT_SKILL_ATTACK &&
                Skill != AT_SKILL_ATTACK_STR && Skill != AT_SKILL_ATTACK_MASTERY && Skill != AT_SKILL_SOUL_BARRIER &&
                Skill != AT_SKILL_SOUL_BARRIER_STR && Skill != AT_SKILL_SOUL_BARRIER_PROFICIENCY &&
                Skill != AT_SKILL_SWELL_LIFE && Skill != AT_SKILL_SWELL_LIFE_STR &&
                Skill != AT_SKILL_SWELL_LIFE_PROFICIENCY && Skill != AT_SKILL_INFINITY_ARROW &&
                Skill != AT_SKILL_INFINITY_ARROW_STR && Skill != AT_SKILL_EXPANSION_OF_WIZARDRY &&
                Skill != AT_SKILL_EXPANSION_OF_WIZARDRY_STR && Skill != AT_SKILL_EXPANSION_OF_WIZARDRY_MASTERY &&
                Skill != AT_SKILL_RECOVER && Skill != AT_SKILL_ALICE_BERSERKER &&
                Skill != AT_SKILL_ALICE_BERSERKER_STR && Skill != AT_SKILL_BerserkerProficiency &&
                Skill != AT_SKILL_IMPROVE_AG && Skill != AT_SKILL_ADD_CRITICAL && Skill != AT_SKILL_ADD_CRITICAL_STR1 &&
                Skill != AT_SKILL_ADD_CRITICAL_STR2 && Skill != AT_SKILL_ADD_CRITICAL_STR3 &&
                Skill != AT_SKILL_PARTY_TELEPORT && (Skill < AT_SKILL_STUN || Skill > AT_SKILL_REMOVAL_BUFF) &&
                Skill != AT_SKILL_BRAND_OF_SKILL)
            {
                return false;
            }
        }
        return false;
    }

    if (gMapManager.IsCursedTemple())
    {
        if (!g_pCursedTempleWindow->IsCursedTempleSkillKey(SelectedCharacter))
        {
            if (g_CursedTemple->IsPartyMember(SelectedCharacter) == true)
            {
                if (!IsCorrectSkillType_FrendlySkill(Skill) && !IsCorrectSkillType_Buff(Skill))
                {
                    return false;
                }
            }
            else
            {
                if (IsCorrectSkillType_FrendlySkill(Skill) || IsCorrectSkillType_Buff(Skill))
                {
                    if (-1 != SelectedCharacter)
                    {
                        return false;
                    }
                }
            }
        }
    }

    if (Skill == AT_SKILL_SUMMON_EXPLOSION || Skill == AT_SKILL_SUMMON_REQUIEM || Skill == AT_SKILL_SUMMON_POLLUTION)
    {
        CheckTarget(c, Skill, Distance);
        if (!CheckTile(c, o, Distance))
        {
            return false;
        }
    }

    if (!gSkillManager.AreSkillAttributeRequirementsMet(Skill))
    {
        return false;
    }

    if (CheckSkillUseCondition(o, Skill) == false)
    {
        return false;
    }

    if (CheckMana(c, Skill) == false)
    {
        return false;
    }

    return true;
}

bool CheckMana(CHARACTER* c, int Skill)
{
    int iMana, iSkillMana;
    gSkillManager.GetSkillInformation(Skill, 1, NULL, &iMana, NULL, &iSkillMana);
    if (CharacterAttribute->Mana < iMana)
    {
        int Index = g_pMyInventory->FindManaItemIndex();

        if (Index != -1)
        {
            SendRequestUse(Index, 0);
        }
        return false;
    }
    if (iSkillMana > CharacterAttribute->SkillMana)
    {
        return false;
    }
    return true;
}

bool IsSkillActionReady(const CHARACTER* c)
{
    const OBJECT* o = &c->Object;
    // The steps of a standing turn (toward the cursor or the server's direction) are a walk animation, but the
    // character stands: the skill's action replaces them and ends the turn where it is (FinishPendingTurn). Without
    // this a click during the turn was dropped.
    const bool steppingStandingTurn = c->TurnAction != -1 && o->CurrentAction == c->TurnAction;
    if (steppingStandingTurn)
    {
        return true;
    }

    if (o->Type == MODEL_PLAYER)
    {
        if (o->CurrentAction < PLAYER_STOP_MALE ||
            o->CurrentAction > PLAYER_STOP_RIDE_WEAPON && o->CurrentAction != PLAYER_STOP_TWO_HAND_SWORD_TWO &&
                o->CurrentAction != PLAYER_SKILL_HELL_BEGIN && o->CurrentAction != PLAYER_DARKLORD_STAND &&
                o->CurrentAction != PLAYER_STOP_RIDE_HORSE && o->CurrentAction != PLAYER_FENRIR_STAND &&
                o->CurrentAction != PLAYER_FENRIR_STAND_TWO_SWORD &&
                o->CurrentAction != PLAYER_FENRIR_STAND_ONE_RIGHT && o->CurrentAction != PLAYER_FENRIR_STAND_ONE_LEFT &&
                !(o->CurrentAction >= PLAYER_RAGE_FENRIR_STAND &&
                  o->CurrentAction <= PLAYER_RAGE_FENRIR_STAND_ONE_LEFT) &&
                o->CurrentAction != PLAYER_RAGE_UNI_STOP_ONE_RIGHT && o->CurrentAction != PLAYER_STOP_RAGEFIGHTER)
        {
            return false;
        }
    }
    else
    {
        if (o->CurrentAction < MONSTER01_STOP1 || o->CurrentAction > MONSTER01_STOP2)
        {
            return false;
        }
    }

    return true;
}

namespace
{
// The skill data marks a buff skill with TypeSkill 1 (Swell Life, Infinity Arrow, ...).
bool IsBuffSkill(ActionSkillType skill)
{
    return g_SkillDatabase.Get(skill).TypeSkill == 1;
}

// The cast animation that fits the mount, as the buffs of the other classes pick it. On foot it is the long
// vitality animation; a right click during it is dropped, so a mount keeps its own shorter one.
int BuffCastAction(const CHARACTER* c)
{
    if (!c->SafeZone)
    {
        switch (c->Helper.Type)
        {
        case MODEL_DARK_HORSE_ITEM:
            return PLAYER_ATTACK_RIDE_ATTACK_MAGIC;
        case MODEL_HORN_OF_UNIRIA:
            return PLAYER_SKILL_RIDER;
        case MODEL_HORN_OF_DINORANT:
            return PLAYER_SKILL_RIDER_FLY;
        case MODEL_HORN_OF_FENRIR:
            return PLAYER_FENRIR_ATTACK_MAGIC;
        default:
            break;
        }
    }
    return PLAYER_SKILL_VITALITY;
}

// The body animation of an attack skill of a class of later seasons. The client has no action set of the season 22
// classes yet (phase 4), so it plays the closest action of the class's weapon and gender.
int LaterSeasonAttackAction(const CHARACTER* c, ActionSkillType skill)
{
    if (GameLogic::Items::IsRideableMountModel(c->Helper.Type))
    {
        return PLAYER_RIDE_SKILL;
    }

    const Data::Skills::SkillCastType castType = g_SkillDatabase.CastType(skill);
    const bool area = castType == Data::Skills::SkillCastType::Area ||
                      castType == Data::Skills::SkillCastType::AreaTarget;
    switch (gCharacterManager.GetBaseClass(c->Class))
    {
    case CLASS_GROWLANCER:
        return area ? PLAYER_ATTACK_SKILL_WHEEL : PLAYER_ATTACK_SPEAR1;
    case CLASS_ILLUSIONKNIGHT:
        switch (skill)
        {
        case AT_SKILL_OVERSTING:
            return PLAYER_ATTACK_SKILL_SWORD3;
        case AT_SKILL_ILLUSION_AVATAR:
            return PLAYER_ATTACK_SKILL_SWORD2;
        default:
            return area ? PLAYER_ATTACK_SKILL_WHEEL : PLAYER_ATTACK_TWO_HAND_SWORD1;
        }
    case CLASS_RUNEWIZARD:
        switch (skill)
        {
        case AT_SKILL_LIGHTNING_STORM:
            return PLAYER_SKILL_LIGHTNING_SHOCK;
        // Not Hellfire's action: the game draws Hellfire's column of fire with it, over the skill's own visual.
        case AT_SKILL_RUNE_PHRASE:
        case AT_SKILL_PLASMA_BALL:
        case AT_SKILL_RUNIC_SPEAR:
            return PLAYER_SKILL_WEAPON1;
        default:
            return PLAYER_SKILL_WEAPON2;
        }
    default:
        return PLAYER_SKILL_VITALITY;
    }
}

// The attack skills of the classes of later seasons, which CastLaterSeasonAttack sends; the buffs are cast by
// CastBuffOnHero. A master skill that is cast takes the place of its base skill, and is sent the same way.
bool IsLaterSeasonAttackSkill(ActionSkillType skill)
{
    return skill == AT_SKILL_MAGICAL_SHOT || (skill >= AT_SKILL_SPIN_STEP && skill <= AT_SKILL_RUNE_PHRASE) ||
           g_SkillDatabase.Get(skill).SkillUseType == SKILL_USE_TYPE_MASTERACTIVE;
}

// Whether the code of the class casts this skill, which a rarity of an item can also grant to all other classes.
bool IsGrantableSkillOfClass(ActionSkillType skill, int classIndex)
{
    switch (skill)
    {
    case AT_SKILL_SWELL_LIFE:
        return classIndex == CLASS_KNIGHT;
    case AT_SKILL_SOUL_BARRIER:
        return classIndex == CLASS_WIZARD;
    case AT_SKILL_HEALING:
    case AT_SKILL_ATTACK:
    case AT_SKILL_DEFENSE:
        return classIndex == CLASS_ELF;
    default:
        return true;
    }
}

// An attack skill of a class of later seasons: the server's SkillType picks the packet (a direct hit goes to its
// target, an area skill to its tile), and the body plays the class's action for it.
void CastLaterSeasonAttack(CHARACTER* c, ActionSkillType skill, float distance)
{
    if (!IsLaterSeasonAttackSkill(skill))
    {
        return;
    }

    OBJECT* o = &c->Object;
    const Data::Skills::SkillCastType castType = g_SkillDatabase.CastType(skill);
    if (castType == Data::Skills::SkillCastType::Direct)
    {
        if (!CheckAttack() || SelectedCharacter < 0 || SelectedCharacter >= MAX_CHARACTERS_CLIENT ||
            CharactersClient[SelectedCharacter].Dead != 0)
        {
            Attacking = -1;
            return;
        }

        if (!CheckTile(c, o, distance))
        {
            const int targetX = static_cast<int>(c->TargetPosition[0] / TERRAIN_SCALE);
            const int targetY = static_cast<int>(c->TargetPosition[1] / TERRAIN_SCALE);
            if (PathFinding2(c->PositionX, c->PositionY, targetX, targetY, &c->Path, distance))
            {
                c->Movement = true;
            }
            else
            {
                Attacking = -1;
            }
            return;
        }

        if (!gSkillManager.CheckSkillDelay(Hero->CurrentSkill))
        {
            return;
        }

        SendRequestMagic(skill, CharactersClient[SelectedCharacter].Key);
        SetAttackSpeed();
        SetAction(o, LaterSeasonAttackAction(c, skill));
        c->Movement = false;
        c->SkillSuccess = true;
        return;
    }

    o->Angle[2] = CreateAngle2D(o->Position, c->TargetPosition);
    const int targetX = static_cast<int>(c->TargetPosition[0] / TERRAIN_SCALE);
    const int targetY = static_cast<int>(c->TargetPosition[1] / TERRAIN_SCALE);
    if (!CheckTile(c, o, distance))
    {
        if (PathFinding2(c->PositionX, c->PositionY, targetX, targetY, &c->Path, distance))
        {
            c->Movement = true;
        }
        else
        {
            Attacking = -1;
        }
        return;
    }

    if (!gSkillManager.CheckSkillDelay(Hero->CurrentSkill))
    {
        return;
    }

    const BYTE position = CalcTargetPos(o->Position[0], o->Position[1], c->TargetPosition[0], c->TargetPosition[1]);
    WORD targetKey = 0xffff;
    if (SelectedCharacter >= 0 && SelectedCharacter < MAX_CHARACTERS_CLIENT)
    {
        targetKey = CharactersClient[SelectedCharacter].Key;
    }

    // Most area skills start at the caster, and the server hits around the tile that the packet carries.
    const bool aimsAtTile = g_SkillDatabase.AimsAtTile(skill);
    SendRequestMagicContinue(skill, aimsAtTile ? targetX : c->PositionX, aimsAtTile ? targetY : c->PositionY,
                             static_cast<BYTE>(o->Angle[2] / 360.f * 256.f), 0, position, targetKey, 0);
    SetAttackSpeed();
    SetAction(o, LaterSeasonAttackAction(c, skill));
    c->Movement = false;
    c->SkillSuccess = true;
}

// The classes of later seasons have no cast code of their own yet (their animations and effects come later), and no
// class has any for a skill of another class which an item grants: such a buff skill is sent as a cast on the hero,
// which the server spreads to the party where the skill does.
void CastBuffOnHero(CHARACTER* c, ActionSkillType skill)
{
    c->SkillSuccess = false;
    if (!gSkillManager.CheckSkillDelay(Hero->CurrentSkill))
    {
        return;
    }

    SendRequestMagic(skill, HeroKey);
    SetAction(&c->Object, BuffCastAction(c));
    c->Movement = false;
    c->SkillSuccess = true;
}
} // namespace

int ExecuteSkill(CHARACTER* c, ActionSkillType Skill, float Distance)
{
    OBJECT* o = &c->Object;

    int ClassIndex = gCharacterManager.GetBaseClass(c->Class);
    const bool laterSeasonClass = !gCharacterManager.IsLegacyClass(static_cast<CLASS_TYPE>(ClassIndex));
    // Cast on the hero: it needs no aim, so the mouse tile must not send the hero walking.
    const bool castsOnHero = (laterSeasonClass && IsBuffSkill(Skill)) ||
                             (!IsGrantableSkillOfClass(Skill, ClassIndex) && GameLogic::Items::IsSkillGrantedToHero(Skill));

    if (!CanExecuteSkill(c, Skill, Distance))
    {
        return 0;
    }

    int iSkillIndex = gSkillManager.FindSkillIndex(Skill);
    if (iSkillIndex == -1)
    {
        return 0;
    }

    Hero->CurrentSkill = iSkillIndex;

    if (gMapManager.IsCursedTemple() && g_pCursedTempleWindow->IsCursedTempleSkillKey(SelectedCharacter))
    {
        g_pCursedTempleWindow->SetCursedTempleSkill(c, o, SelectedCharacter);
        return 0;
    }

    if (c->Movement)
    {
        c->SkillSuccess = false;
    }

    if (
        g_pOption->IsAutoAttack()
        && gMapManager.WorldActive != WD_6STADIUM
        && gMapManager.InChaosCastle() == false)
    {
        if (ClassIndex == CLASS_ELF
            && (Skill != AT_SKILL_TRIPLE_SHOT
                && Skill != AT_SKILL_TRIPLE_SHOT_STR
                && Skill != AT_SKILL_TRIPLE_SHOT_MASTERY
                && Skill != AT_SKILL_MULTI_SHOT
                && Skill != AT_SKILL_BOW
                && Skill != AT_SKILL_PENETRATION
                && Skill != AT_SKILL_PENETRATION_STR
                && Skill != AT_SKILL_BLAST_CROSSBOW4
                && Skill != AT_SKILL_PLASMA_STORM_FENRIR
                ))
        {
            Attacking = -1;
        }
        else if (ClassIndex == CLASS_KNIGHT && (Skill == AT_SKILL_SWELL_LIFE || Skill == AT_SKILL_SWELL_LIFE_STR || Skill == AT_SKILL_SWELL_LIFE_PROFICIENCY))
        {
            Attacking = -1;
        }
        else if (ClassIndex == CLASS_DARK_LORD
            && (Skill == AT_SKILL_ADD_CRITICAL || Skill == AT_SKILL_ADD_CRITICAL_STR1 || Skill == AT_SKILL_ADD_CRITICAL_STR2 || Skill == AT_SKILL_ADD_CRITICAL_STR3
                || Skill == AT_SKILL_PARTY_TELEPORT))
        {
            Attacking = -1;
        }
        else if (ClassIndex == CLASS_WIZARD
            && (Skill == AT_SKILL_NOVA_BEGIN || Skill == AT_SKILL_NOVA))
        {
            Attacking = -1;
        }
        else if (Skill >= AT_SKILL_STUN && Skill <= AT_SKILL_REMOVAL_BUFF)
        {
            Attacking = -1;
        }
        else if (Skill == AT_SKILL_BRAND_OF_SKILL)
        {
            Attacking = -1;
        }
        else if (castsOnHero)
        {
            Attacking = -1;
        }
        else if (Skill == AT_SKILL_ALICE_THORNS || Skill == AT_SKILL_ALICE_BERSERKER ||
                 Skill == AT_SKILL_ALICE_BERSERKER_STR || Skill == AT_SKILL_BerserkerProficiency ||
                 Skill == AT_SKILL_ALICE_SLEEP || Skill == AT_SKILL_ALICE_SLEEP_STR || Skill == AT_SKILL_ALICE_BLIND ||
                 Skill == AT_SKILL_ALICE_WEAKNESS || Skill == AT_SKILL_ALICE_ENERVATION)
        {
            Attacking = -1;
        }
        else if (AT_SKILL_ATT_UP_OURFORCES == Skill
            || AT_SKILL_HP_UP_OURFORCES == Skill
            || AT_SKILL_HP_UP_OURFORCES_STR == Skill
            || AT_SKILL_DEF_UP_OURFORCES == Skill
            || AT_SKILL_DEF_UP_OURFORCES_STR == Skill
            || AT_SKILL_DEF_UP_OURFORCES_MASTERY == Skill
            )
        {
            Attacking = -1;
        }
        else
        {
            Attacking = 2;
        }
    }

    if (!IsSkillActionReady(c))
    {
        if (o->Type == MODEL_PLAYER)
            MouseRButtonPress = 0;
        return 0;
    }

    if (castsOnHero && !laterSeasonClass)
    {
        CastBuffOnHero(c, Skill);
        return static_cast<int>(ExecuteSkillComplete(c));
    }

    if (ClassIndex != CLASS_WIZARD && !castsOnHero)
    {
        CheckTarget(c, Skill, Distance);

        if (CheckWall((c->PositionX), (c->PositionY), TargetX, TargetY))
        {
            for (int i = EQUIPMENT_WEAPON_RIGHT; i <= EQUIPMENT_WEAPON_LEFT; i++)
            {
                if (ClassIndex == CLASS_KNIGHT
                    || ClassIndex == CLASS_DARK
                    || ClassIndex == CLASS_DARK_LORD
                    || ClassIndex == CLASS_RAGEFIGHTER)
                {
                    bool bOk = false;
                    if (!GameLogic::Items::IsRideableMountModel(c->Helper.Type))
                    {
                        bOk = true;
                    }
                    else
                    {
                        switch (Skill)
                        {
                        case AT_SKILL_CHAOTIC_DISEIER:
                        case AT_SKILL_IMPALE:
                        case AT_SKILL_RIDER:
                        case AT_SKILL_DEATHSTAB:
                        case AT_SKILL_DEATHSTAB_STR:
                        case AT_SKILL_FORCE:
                        case AT_SKILL_FORCE_WAVE:
                        case AT_SKILL_FORCE_WAVE_STR:
                        case AT_SKILL_FIREBURST:
                        case AT_SKILL_FIREBURST_STR:
                        case AT_SKILL_FIREBURST_MASTERY:
                        case AT_SKILL_EARTHSHAKE:
                        case AT_SKILL_EARTHSHAKE_STR:
                        case AT_SKILL_EARTHSHAKE_MASTERY:
                        case AT_SKILL_THUNDER_STRIKE:
                        case AT_SKILL_SPACE_SPLIT:
                        case AT_SKILL_PLASMA_STORM_FENRIR:
                        case AT_SKILL_FIRE_SCREAM:
                        case AT_SKILL_FIRE_SCREAM_STR:
                            bOk = true;
                            break;
                        default:
                            break;
                        }
                    }

                    if (bOk)
                    {
                        g_MovementSkill.m_bMagic = TRUE;
                        g_MovementSkill.m_iSkill = Hero->CurrentSkill;
                        g_MovementSkill.m_iTarget = CheckAttack() ? SelectedCharacter : -1;
                        if (SkillWarrior(c, CharacterMachine->GetEffectiveEquipment(i)))
                        {
                            return (int) ExecuteSkillComplete(c);
                        }
                    }
                }
                if (ClassIndex == CLASS_ELF)
                {
                    g_MovementSkill.m_bMagic = TRUE;
                    g_MovementSkill.m_iSkill = Hero->CurrentSkill;
                    g_MovementSkill.m_iTarget = CheckAttack() ? SelectedCharacter : -1;
                    if (SkillElf(c, CharacterMachine->GetEffectiveEquipment(i)))
                    {
                        return (int) ExecuteSkillComplete(c);
                    }
                }
            }
        }
        else
        {
            if (PathFinding2((c->PositionX), (c->PositionY), TargetX, TargetY, &c->Path))
            {
                SendMove(c, o);
                return 0;
            }
            else
            {
                ZeroMemory(&g_MovementSkill, sizeof(g_MovementSkill));
                g_MovementSkill.m_iTarget = -1;
                return -1;
            }
        }
    }
    if (ClassIndex == CLASS_ELF)
    {
        GameLogic::Combat::AttackElf(c, Skill, Distance);
    }
    if (ClassIndex == CLASS_KNIGHT || ClassIndex == CLASS_DARK || ClassIndex == CLASS_DARK_LORD)
    {
        GameLogic::Combat::AttackKnight(c, Skill, Distance);
    }
    if (ClassIndex == CLASS_RAGEFIGHTER)
    {
        AttackRagefighter(c, Skill, Distance);
    }
    if (ClassIndex == CLASS_WIZARD || ClassIndex == CLASS_DARK || ClassIndex == CLASS_SUMMONER)
    {
        GameLogic::Combat::AttackWizard(c, Skill, Distance);
    }
    if ((Skill >= AT_SKILL_STUN && Skill <= AT_SKILL_REMOVAL_BUFF))
    {
        GameLogic::Combat::AttackCommon(c, Skill, Distance);
    }
    if (laterSeasonClass)
    {
        if (castsOnHero)
        {
            CastBuffOnHero(c, Skill);
        }
        else if (IsLaterSeasonAttackSkill(Skill))
        {
            CastLaterSeasonAttack(c, Skill, Distance);
        }
    }

    return (int) ExecuteSkillComplete(c);
}

bool ExecuteSkillComplete(CHARACTER* c)
{
    return c->SkillSuccess && !c->Movement;
}
}
