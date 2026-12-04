#include <doctest.h>

#include "Character/CharacterCreationUnlock.h"
#include "Character/ClassStartStats.h"

using GameLogic::CharacterCreation::IsClassUnlocked;
using GameLogic::Characters::GetStartStats;

TEST_CASE("the classes without an unlock bit are always open [ui][char-make]")
{
    CHECK(IsClassUnlocked(CLASS_WIZARD, 0));
    CHECK(IsClassUnlocked(CLASS_KNIGHT, 0));
    CHECK(IsClassUnlocked(CLASS_ELF, 0));
}

TEST_CASE("each unlock bit opens only its own class [ui][char-make]")
{
    struct Case
    {
        CLASS_TYPE baseClass;
        BYTE flag;
    };
    constexpr Case cases[] = {
        {CLASS_SUMMONER, 0x01},      {CLASS_DARK_LORD, 0x02},  {CLASS_DARK, 0x04},
        {CLASS_RAGEFIGHTER, 0x08},   {CLASS_GROWLANCER, 0x10}, {CLASS_RUNEWIZARD, 0x20},
        {CLASS_ILLUSIONKNIGHT, 0x40},
    };
    for (const Case& unlocked : cases)
    {
        CAPTURE(static_cast<int>(unlocked.baseClass));
        CHECK_FALSE(IsClassUnlocked(unlocked.baseClass, 0));
        for (const Case& other : cases)
        {
            CHECK(IsClassUnlocked(other.baseClass, unlocked.flag) == (other.baseClass == unlocked.baseClass));
        }
    }
}

TEST_CASE("the new classes start with the stats the server gives them [ui][char-make]")
{
    const auto growLancer = GetStartStats(CLASS_GROWLANCER);
    CHECK(growLancer.strength == 30);
    CHECK(growLancer.agility == 30);
    CHECK(growLancer.vitality == 25);
    CHECK(growLancer.energy == 24);

    const auto runeWizard = GetStartStats(CLASS_RUNEWIZARD);
    CHECK(runeWizard.strength == 13);
    CHECK(runeWizard.energy == 40);

    const auto illusionKnight = GetStartStats(CLASS_ILLUSIONKNIGHT);
    CHECK(illusionKnight.agility == 28);
    CHECK(illusionKnight.energy == 10);

    CHECK(GetStartStats(CLASS_DARK_LORD).command == 25);
    CHECK(GetStartStats(CLASS_SOULMASTER).strength == 0);
}
