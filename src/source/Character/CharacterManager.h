#pragma once

class CCharacterManager
{
public:
    CCharacterManager();
    virtual ~CCharacterManager();
    CLASS_TYPE ChangeServerClassTypeToClientClassType(const SERVER_CLASS_TYPE byServerClassType);
    SERVER_CLASS_TYPE ChangeClientClassTypeToServerClassType(const CLASS_TYPE byClientClassType);
    bool IsSecondClass(const CLASS_TYPE byClass);
    bool IsThirdClass(const CLASS_TYPE byClass);
    bool IsMasterLevel(const CLASS_TYPE byClass);
    bool IsMasterExperienceActive(const CLASS_TYPE byClass, const int level);
    // The hero's master level; 0 for a hero whose class has none, and 0 after a character is picked until the server
    // sends the new hero's (ForgetHeroMasterLevel).
    int GetHeroMasterLevel();
    // The level an item's required level is held against: the hero's level plus master level; 0 without a hero.
    int GetHeroTotalLevel();
    // Forgets the master level values of the hero before, when a character is picked: the new hero's come from the
    // server after it enters the game.
    void ForgetHeroMasterLevel();
    CLASS_TYPE GetBaseClass(CLASS_TYPE iClass);
    const wchar_t* GetCharacterClassText(const CLASS_TYPE byClass);

    int IsFemale(CLASS_TYPE iClass)
    {
        const CLASS_TYPE modelBaseClass = this->GetBaseClass(this->GetModelStandInClass(iClass));
        return (modelBaseClass == CLASS_ELF || modelBaseClass == CLASS_SUMMONER);
    }
    CLASS_SKIN_INDEX GetSkinModelIndex(const CLASS_TYPE byClass);
    // Whether the class is one of the Season 6 classes. Only those have a column in the tables that hold MAX_CLASS
    // base classes (item and skill requirements, quests, model slots).
    bool IsLegacyClass(const CLASS_TYPE byClass);
    // The column of the class's base class in the item class requirements (RequireClass, MAX_ITEM_CLASS columns),
    // -1 for none.
    int GetItemClassColumn(const CLASS_TYPE byClass);
    // The class of the item class requirement column `column` at class step `step` (1 to 3), CLASS_UNDEFINED for none.
    CLASS_TYPE GetItemClassColumnClass(int column, int step);
    // The Season 6 class whose models a class of a later season borrows until it has its own; the class itself for
    // the Season 6 classes.
    CLASS_TYPE GetModelStandInClass(const CLASS_TYPE byClass);
    BYTE GetStepClass(const CLASS_TYPE byClass);
    int GetEquipedBowType(const CHARACTER* pChar);
    int GetEquipedBowType();
    int GetEquipedBowType(const ITEM* pItem);
    int GetEquipedBowType_Skill();
    void GetMagicSkillDamage(int iType, int* piMinDamage, int* piMaxDamage);
    void GetCurseSkillDamage(int iType, int* piMinDamage, int* piMaxDamage);
    void GetSkillDamage(int iType, int* piMinDamage, int* piMaxDamage);

public:
};

extern CCharacterManager gCharacterManager;
