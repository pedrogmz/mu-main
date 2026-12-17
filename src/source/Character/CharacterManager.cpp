// CharacterManager.cpp: implementation of the CCharacterManager class.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CharacterManager.h"
#include "GameLogic/Items/CSItemOption.h"
#include "I18N/All.h"
#include "GameLogic/Skills/SkillManager.h"
#include "Engine/Object/ZzzInfomation.h"
#include "GameLogic/Items/ItemCategories.h"
#include "Network/Server/WSclient.h"
#include "Data/GameData/SkillData/SkillDatabase.h"

#include <algorithm>
#include <array>

namespace
{
    struct ClassTextEntry
    {
        CLASS_TYPE type;
        const wchar_t* const* text;
    };

    const wchar_t* const* const kDefaultClassText = &I18N::Game::ErrorCode;
    constexpr int kMasterExperienceUnlockLevel = 400;

    const ClassTextEntry kClassTextEntries[] = {
        {CLASS_WIZARD, &I18N::Game::DarkWizard},
        {CLASS_SOULMASTER, &I18N::Game::SoulMaster},
        {CLASS_GRANDMASTER, &I18N::Game::GrandMaster},
        {CLASS_KNIGHT, &I18N::Game::DarkKnight},
        {CLASS_BLADEKNIGHT, &I18N::Game::BladeKnight},
        {CLASS_BLADEMASTER, &I18N::Game::BladeMaster},
        {CLASS_ELF, &I18N::Game::Elf},
        {CLASS_MUSEELF, &I18N::Game::MuseElf},
        {CLASS_HIGHELF, &I18N::Game::HighElf},
        {CLASS_DARK, &I18N::Game::MagicGladiator},
        {CLASS_DUELMASTER, &I18N::Game::DualMaster},
        {CLASS_DARK_LORD, &I18N::Game::DarkLord},
        {CLASS_LORDEMPEROR, &I18N::Game::LordEmperor},
        {CLASS_SUMMONER, &I18N::Game::Summoner},
        {CLASS_BLOODYSUMMONER, &I18N::Game::BloodySummoner},
        {CLASS_DIMENSIONMASTER, &I18N::Game::DimensionMaster},
        {CLASS_RAGEFIGHTER, &I18N::Game::RageFighter},
        {CLASS_TEMPLENIGHT, &I18N::Game::FistMaster},
        {CLASS_GROWLANCER, &I18N::Game::GrowLancer},
        {CLASS_MIRAGELANCER, &I18N::Game::MirageLancer},
        {CLASS_SHININGLANCER, &I18N::Game::ShiningLancer},
        {CLASS_RUNEWIZARD, &I18N::Game::RuneWizard},
        {CLASS_RUNESPELLMASTER, &I18N::Game::RuneSpellMaster},
        {CLASS_GRANDRUNEMASTER, &I18N::Game::GrandRuneMaster},
        {CLASS_ILLUSIONKNIGHT, &I18N::Game::IllusionKnight},
        {CLASS_MIRAGEKNIGHT, &I18N::Game::MirageKnight},
        {CLASS_ILLUSIONMASTER, &I18N::Game::IllusionMaster},
    };

    struct ServerClassEntry
    {
        CLASS_TYPE clientClass;
        SERVER_CLASS_TYPE serverClass;
    };

    // Every class with its number in the protocol. The server numbers are base * 4 + step (first class + 0, second
    // class + 2, third class + 3).
    constexpr ServerClassEntry kServerClassEntries[] = {
        {CLASS_WIZARD, DarkWizard},
        {CLASS_SOULMASTER, SoulMaster},
        {CLASS_GRANDMASTER, GrandMaster},
        {CLASS_KNIGHT, DarkKnight},
        {CLASS_BLADEKNIGHT, BladeKnight},
        {CLASS_BLADEMASTER, BladeMaster},
        {CLASS_ELF, FairyElf},
        {CLASS_MUSEELF, MuseElf},
        {CLASS_HIGHELF, HighElf},
        {CLASS_DARK, MagicGladiator},
        {CLASS_DUELMASTER, DuelMaster},
        {CLASS_DARK_LORD, DarkLord},
        {CLASS_LORDEMPEROR, LordEmperor},
        {CLASS_SUMMONER, Summoner},
        {CLASS_BLOODYSUMMONER, BloodySummoner},
        {CLASS_DIMENSIONMASTER, DimensionMaster},
        {CLASS_RAGEFIGHTER, RageFighter},
        {CLASS_TEMPLENIGHT, FistMaster},
        {CLASS_GROWLANCER, GrowLancer},
        {CLASS_MIRAGELANCER, MirageLancer},
        {CLASS_SHININGLANCER, ShiningLancer},
        {CLASS_RUNEWIZARD, RuneWizard},
        {CLASS_RUNESPELLMASTER, RuneSpellMaster},
        {CLASS_GRANDRUNEMASTER, GrandRuneMaster},
        {CLASS_ILLUSIONKNIGHT, IllusionKnight},
        {CLASS_MIRAGEKNIGHT, MirageKnight},
        {CLASS_ILLUSIONMASTER, IllusionMaster},
    };
}

CCharacterManager gCharacterManager;

CCharacterManager::CCharacterManager() // OK
{
}

CCharacterManager::~CCharacterManager() // OK
{
}

CLASS_TYPE CCharacterManager::ChangeServerClassTypeToClientClassType(const SERVER_CLASS_TYPE byServerClassType)
{
    const auto it = std::find_if(std::begin(kServerClassEntries), std::end(kServerClassEntries),
                                 [byServerClassType](const ServerClassEntry& entry)
                                 { return entry.serverClass == byServerClassType; });
    return (it != std::end(kServerClassEntries)) ? it->clientClass : CLASS_WIZARD;
}

SERVER_CLASS_TYPE CCharacterManager::ChangeClientClassTypeToServerClassType(const CLASS_TYPE byClientClassType)
{
    const auto it = std::find_if(std::begin(kServerClassEntries), std::end(kServerClassEntries),
                                 [byClientClassType](const ServerClassEntry& entry)
                                 { return entry.clientClass == byClientClassType; });
    return (it != std::end(kServerClassEntries)) ? it->serverClass : DarkWizard;
}

CLASS_TYPE CCharacterManager::GetBaseClass(CLASS_TYPE iClass)
{
    switch (iClass)
    {
    case CLASS_GRANDMASTER:
    case CLASS_SOULMASTER:
        return CLASS_WIZARD;
    case CLASS_BLADEKNIGHT:
    case CLASS_BLADEMASTER:
        return CLASS_KNIGHT;
    case CLASS_MUSEELF:
    case CLASS_HIGHELF:
        return CLASS_ELF;
    case CLASS_BLOODYSUMMONER:
    case CLASS_DIMENSIONMASTER:
        return CLASS_SUMMONER;
    case CLASS_DUELMASTER:
        return CLASS_DARK;
    case CLASS_LORDEMPEROR:
        return CLASS_DARK_LORD;
    case CLASS_TEMPLENIGHT:
        return CLASS_RAGEFIGHTER;
    case CLASS_MIRAGELANCER:
    case CLASS_SHININGLANCER:
        return CLASS_GROWLANCER;
    case CLASS_RUNESPELLMASTER:
    case CLASS_GRANDRUNEMASTER:
        return CLASS_RUNEWIZARD;
    case CLASS_MIRAGEKNIGHT:
    case CLASS_ILLUSIONMASTER:
        return CLASS_ILLUSIONKNIGHT;
    // Every class is listed, without a default: a new class makes the compiler ask for its base class.
    case CLASS_WIZARD:
    case CLASS_KNIGHT:
    case CLASS_ELF:
    case CLASS_DARK:
    case CLASS_DARK_LORD:
    case CLASS_SUMMONER:
    case CLASS_RAGEFIGHTER:
    case CLASS_GROWLANCER:
    case CLASS_RUNEWIZARD:
    case CLASS_ILLUSIONKNIGHT:
    case CLASS_UNDEFINED:
        break;
    }

    return iClass;
}

bool CCharacterManager::IsSecondClass(const CLASS_TYPE byClass)
{
    switch (byClass)
    {
    case CLASS_SOULMASTER:
    case CLASS_BLADEKNIGHT:
    case CLASS_MUSEELF:
    case CLASS_BLOODYSUMMONER:
    case CLASS_MIRAGELANCER:
    case CLASS_RUNESPELLMASTER:
    case CLASS_MIRAGEKNIGHT:
        return true;
    // Every class is listed, without a default: a new class makes the compiler ask which step it is.
    case CLASS_WIZARD:
    case CLASS_KNIGHT:
    case CLASS_ELF:
    case CLASS_DARK:
    case CLASS_DARK_LORD:
    case CLASS_SUMMONER:
    case CLASS_RAGEFIGHTER:
    case CLASS_GRANDMASTER:
    case CLASS_BLADEMASTER:
    case CLASS_HIGHELF:
    case CLASS_DUELMASTER:
    case CLASS_LORDEMPEROR:
    case CLASS_DIMENSIONMASTER:
    case CLASS_TEMPLENIGHT:
    case CLASS_GROWLANCER:
    case CLASS_RUNEWIZARD:
    case CLASS_ILLUSIONKNIGHT:
    case CLASS_SHININGLANCER:
    case CLASS_GRANDRUNEMASTER:
    case CLASS_ILLUSIONMASTER:
    case CLASS_UNDEFINED:
        break;
    }

    return false;
}

bool CCharacterManager::IsThirdClass(const CLASS_TYPE byClass)
{
    switch (byClass)
    {
    case CLASS_GRANDMASTER:
    case CLASS_BLADEMASTER:
    case CLASS_HIGHELF:
    case CLASS_DIMENSIONMASTER:
    case CLASS_DUELMASTER:
    case CLASS_LORDEMPEROR:
    case CLASS_TEMPLENIGHT:
    case CLASS_SHININGLANCER:
    case CLASS_GRANDRUNEMASTER:
    case CLASS_ILLUSIONMASTER:
        return true;
    // Every class is listed, without a default: a new class makes the compiler ask which step it is.
    case CLASS_WIZARD:
    case CLASS_KNIGHT:
    case CLASS_ELF:
    case CLASS_DARK:
    case CLASS_DARK_LORD:
    case CLASS_SUMMONER:
    case CLASS_RAGEFIGHTER:
    case CLASS_SOULMASTER:
    case CLASS_BLADEKNIGHT:
    case CLASS_MUSEELF:
    case CLASS_BLOODYSUMMONER:
    case CLASS_GROWLANCER:
    case CLASS_RUNEWIZARD:
    case CLASS_ILLUSIONKNIGHT:
    case CLASS_MIRAGELANCER:
    case CLASS_RUNESPELLMASTER:
    case CLASS_MIRAGEKNIGHT:
    case CLASS_UNDEFINED:
        break;
    }

    return false;
}

bool CCharacterManager::IsMasterLevel(const CLASS_TYPE byClass)
{
    return this->IsThirdClass(byClass);
}

int CCharacterManager::GetHeroMasterLevel()
{
    if (CharacterAttribute == nullptr || !this->IsMasterLevel(CharacterAttribute->Class))
    {
        return 0;
    }
    return Master_Level_Data.nMLevel;
}

int CCharacterManager::GetHeroTotalLevel()
{
    return CharacterAttribute != nullptr ? CharacterAttribute->Level + this->GetHeroMasterLevel() : 0;
}

void CCharacterManager::ForgetHeroMasterLevel()
{
    Master_Level_Data = {};
}

bool CCharacterManager::IsMasterExperienceActive(const CLASS_TYPE byClass, const int level)
{
    return this->IsMasterLevel(byClass) && level >= kMasterExperienceUnlockLevel;
}

const wchar_t* CCharacterManager::GetCharacterClassText(const CLASS_TYPE byCharacterClass)
{
    const auto it =
        std::find_if(std::begin(kClassTextEntries), std::end(kClassTextEntries),
                     [byCharacterClass](const ClassTextEntry& entry) { return entry.type == byCharacterClass; });
    return (it != std::end(kClassTextEntries)) ? *it->text : *kDefaultClassText;
}

CLASS_SKIN_INDEX CCharacterManager::GetSkinModelIndex(const CLASS_TYPE byClass)
{
    switch (byClass)
    {
    case CLASS_BLOODYSUMMONER: return SKIN_CLASS_BLOODYSUMMONER;
    case CLASS_GRANDMASTER: return SKIN_CLASS_GRANDMASTER;
    case CLASS_BLADEMASTER: return SKIN_CLASS_BLADEMASTER;
    case CLASS_HIGHELF: return SKIN_CLASS_HIGHELF;
    case CLASS_DUELMASTER:return SKIN_CLASS_DUELMASTER;
    case CLASS_LORDEMPEROR: return SKIN_CLASS_LORDEMPEROR;
    case CLASS_DIMENSIONMASTER: return SKIN_CLASS_DIMENSIONMASTER;
    case CLASS_TEMPLENIGHT: return SKIN_CLASS_TEMPLENIGHT;
    // The classes of later seasons have skins of their own; without their body files they wear the body of their
    // stand-in (Engine::Object::OpenLaterClassBodyParts).
    case CLASS_GROWLANCER: return SKIN_CLASS_GROWLANCER;
    case CLASS_RUNEWIZARD: return SKIN_CLASS_RUNEWIZARD;
    case CLASS_ILLUSIONKNIGHT: return SKIN_CLASS_ILLUSIONKNIGHT;
    case CLASS_MIRAGELANCER: return SKIN_CLASS_MIRAGELANCER;
    case CLASS_RUNESPELLMASTER: return SKIN_CLASS_RUNESPELLMASTER;
    case CLASS_MIRAGEKNIGHT: return SKIN_CLASS_MIRAGEKNIGHT;
    case CLASS_SHININGLANCER: return SKIN_CLASS_SHININGLANCER;
    case CLASS_GRANDRUNEMASTER: return SKIN_CLASS_GRANDRUNEMASTER;
    case CLASS_ILLUSIONMASTER: return SKIN_CLASS_ILLUSIONMASTER;
    // Every class is listed, without a default: a new class makes the compiler ask for its skin. These classes
    // use the skin with their own number.
    case CLASS_WIZARD:
    case CLASS_KNIGHT:
    case CLASS_ELF:
    case CLASS_DARK:
    case CLASS_DARK_LORD:
    case CLASS_SUMMONER:
    case CLASS_RAGEFIGHTER:
    case CLASS_SOULMASTER:
    case CLASS_BLADEKNIGHT:
    case CLASS_MUSEELF:
    case CLASS_UNDEFINED:
        break;
    }

    return static_cast<CLASS_SKIN_INDEX>(byClass);
}

bool CCharacterManager::IsLegacyClass(const CLASS_TYPE byClass)
{
    return byClass <= CLASS_TEMPLENIGHT;
}

namespace
{
// The base classes of the item class requirement columns after the MAX_CLASS Season 6 ones.
constexpr std::array<CLASS_TYPE, MAX_ITEM_CLASS - MAX_CLASS> LaterItemClassColumns = {CLASS_GROWLANCER, CLASS_RUNEWIZARD,
                                                                                      CLASS_ILLUSIONKNIGHT};
} // namespace

int CCharacterManager::GetItemClassColumn(const CLASS_TYPE byClass)
{
    if (byClass == CLASS_UNDEFINED)
        return -1;
    const CLASS_TYPE baseClass = this->GetBaseClass(byClass);
    if (this->IsLegacyClass(baseClass))
        return baseClass;
    const auto later = std::ranges::find(LaterItemClassColumns, baseClass);
    return later == LaterItemClassColumns.end() ? -1
                                                : MAX_CLASS + static_cast<int>(later - LaterItemClassColumns.begin());
}

CLASS_TYPE CCharacterManager::GetItemClassColumnClass(int column, int step)
{
    if (column < MAX_CLASS || column >= MAX_ITEM_CLASS || step < 1 || step > 3)
        return CLASS_UNDEFINED;
    // The forms of a class of a later season: the first class, then its second and third, MAX_ITEM_CLASS - MAX_CLASS
    // classes apart in CLASS_TYPE.
    constexpr int ClassesPerStep = MAX_ITEM_CLASS - MAX_CLASS;
    return static_cast<CLASS_TYPE>(LaterItemClassColumns[column - MAX_CLASS] + (step - 1) * ClassesPerStep);
}

CLASS_TYPE CCharacterManager::GetModelStandInClass(const CLASS_TYPE byClass)
{
    switch (byClass)
    {
    // Grow Lancer: a female fighter, like the elf.
    case CLASS_GROWLANCER:
        return CLASS_ELF;
    case CLASS_MIRAGELANCER:
        return CLASS_MUSEELF;
    case CLASS_SHININGLANCER:
        return CLASS_HIGHELF;
    // Rune Wizard: a female caster, like the summoner.
    case CLASS_RUNEWIZARD:
        return CLASS_SUMMONER;
    case CLASS_RUNESPELLMASTER:
        return CLASS_BLOODYSUMMONER;
    case CLASS_GRANDRUNEMASTER:
        return CLASS_DIMENSIONMASTER;
    // Illusion Knight: a male swordsman, like the knight.
    case CLASS_ILLUSIONKNIGHT:
        return CLASS_KNIGHT;
    case CLASS_MIRAGEKNIGHT:
        return CLASS_BLADEKNIGHT;
    case CLASS_ILLUSIONMASTER:
        return CLASS_BLADEMASTER;
    // Every class is listed, without a default: a new class makes the compiler ask for its stand-in. The Season 6
    // classes have their own models.
    case CLASS_WIZARD:
    case CLASS_KNIGHT:
    case CLASS_ELF:
    case CLASS_DARK:
    case CLASS_DARK_LORD:
    case CLASS_SUMMONER:
    case CLASS_RAGEFIGHTER:
    case CLASS_SOULMASTER:
    case CLASS_BLADEKNIGHT:
    case CLASS_MUSEELF:
    case CLASS_BLOODYSUMMONER:
    case CLASS_GRANDMASTER:
    case CLASS_BLADEMASTER:
    case CLASS_HIGHELF:
    case CLASS_DUELMASTER:
    case CLASS_LORDEMPEROR:
    case CLASS_DIMENSIONMASTER:
    case CLASS_TEMPLENIGHT:
    case CLASS_UNDEFINED:
        break;
    }

    return byClass;
}

BYTE CCharacterManager::GetStepClass(const CLASS_TYPE byClass)
{
    if (IsThirdClass(byClass))
    {
        return 3;
    }
    else if (this->IsSecondClass(byClass) == true && this->IsThirdClass(byClass) == false)
    {
        return 2;
    }
    else
    {
        return 1;
    }
}

int CCharacterManager::GetEquipedBowType(const CHARACTER* pChar)
{
    if (GameLogic::Items::IsBowModel(pChar->Weapon[1].Type))
    {
        return BOWTYPE_BOW;
    }
    if (GameLogic::Items::IsCrossbowModel(pChar->Weapon[0].Type))
    {
        return BOWTYPE_CROSSBOW;
    }
    return BOWTYPE_NONE;
}

int CCharacterManager::GetEquipedBowType()
{
    const ITEM& left = CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT];
    if (GameLogic::Items::IsBowType(left.Type))
    {
        return BOWTYPE_BOW;
    }

    const ITEM& right = CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT];
    if (GameLogic::Items::IsCrossbowType(right.Type))
    {
        return BOWTYPE_CROSSBOW;
    }

    return BOWTYPE_NONE;
}

int CCharacterManager::GetEquipedBowType(const ITEM* pItem)
{
    if (GameLogic::Items::IsBowType(pItem->Type))
    {
        return BOWTYPE_BOW;
    }

    if (GameLogic::Items::IsCrossbowType(pItem->Type))
    {
        return BOWTYPE_CROSSBOW;
    }
    return BOWTYPE_NONE;
}

int CCharacterManager::GetEquipedBowType_Skill()
{
    const ITEM& left = CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT];
    const ITEM& right = CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT];

    if (GameLogic::Items::IsBowType(left.Type) && right.Type == ITEM_ARROWS)
    {
        return BOWTYPE_BOW;
    }

    if (GameLogic::Items::IsCrossbowType(right.Type) && left.Type == ITEM_BOLT)
    {
        return BOWTYPE_CROSSBOW;
    }

    return BOWTYPE_NONE;
}

void CCharacterManager::GetMagicSkillDamage(int iType, int* piMinDamage, int* piMaxDamage)
{
    if (AT_SKILL_SUMMON_EXPLOSION <= iType && iType <= AT_SKILL_SUMMON_REQUIEM)
    {
        *piMinDamage = CharacterMachine->Character.MagicDamageMin;
        *piMaxDamage = CharacterMachine->Character.MagicDamageMax;
        return;
    }

    const SKILL_ATTRIBUTE* p = &g_SkillDatabase.Get(iType);

    int Damage = p->Damage;

    *piMinDamage = CharacterMachine->Character.MagicDamageMin + Damage;
    *piMaxDamage = CharacterMachine->Character.MagicDamageMax + Damage + Damage / 2;

    WORD magicPower = 0;
    g_csItemOption.PlusSpecial(&magicPower, AT_SET_OPTION_IMPROVE_MAGIC_POWER);
    Damage = magicPower;
    if (Damage != 0)
    {
        float fratio = 1.f + (float)Damage / 100.f;
        *piMinDamage *= fratio;
        *piMaxDamage *= fratio;
    }

    Damage = 0;
    g_csItemOption.PlusMastery(&Damage, p->MasteryType);
    WORD skillAttack = 0;
    g_csItemOption.PlusSpecial(&skillAttack, AT_SET_OPTION_IMPROVE_SKILL_ATTACK);
    Damage += skillAttack;
    *piMinDamage += Damage;
    *piMaxDamage += Damage;
}

void CCharacterManager::GetCurseSkillDamage(int iType, int* piMinDamage, int* piMaxDamage)
{
    if (CLASS_SUMMONER != gCharacterManager.GetBaseClass(CharacterMachine->Character.Class))
        return;

    if (AT_SKILL_SUMMON_EXPLOSION <= iType && iType <= AT_SKILL_SUMMON_REQUIEM)
    {
        const SKILL_ATTRIBUTE* p = &g_SkillDatabase.Get(iType);
        *piMinDamage = CharacterMachine->Character.CurseDamageMin + p->Damage;
        *piMaxDamage = CharacterMachine->Character.CurseDamageMax + p->Damage + p->Damage / 2;
    }
    else
    {
        *piMinDamage = CharacterMachine->Character.CurseDamageMin;
        *piMaxDamage = CharacterMachine->Character.CurseDamageMax;
    }
}

void CCharacterManager::GetSkillDamage(int iType, int* piMinDamage, int* piMaxDamage)
{
    const SKILL_ATTRIBUTE* p = &g_SkillDatabase.Get(iType);

    int Damage = p->Damage;

    *piMinDamage = Damage;
    *piMaxDamage = Damage + Damage / 2;

    Damage = 0;
    g_csItemOption.PlusMastery(&Damage, p->MasteryType);
    WORD skillAttack = 0;
    g_csItemOption.PlusSpecial(&skillAttack, AT_SET_OPTION_IMPROVE_SKILL_ATTACK);
    Damage += skillAttack;
    *piMinDamage += Damage;
    *piMaxDamage += Damage;
}
