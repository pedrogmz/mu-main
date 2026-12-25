#include <doctest.h>

#include "Character/CharacterCreationUnlock.h"
#include "Character/ClassStartStats.h"

using GameLogic::CharacterCreation::IsClassUnlocked;
using GameLogic::CharacterCreation::RequiredLevel;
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

TEST_CASE("a locked class names the character level that unlocks it [ui][char-make]")
{
    CHECK(RequiredLevel(CLASS_RAGEFIGHTER) == 150);
    CHECK(RequiredLevel(CLASS_GROWLANCER) == 200);
    CHECK(RequiredLevel(CLASS_DARK) == 220);
    CHECK(RequiredLevel(CLASS_DARK_LORD) == 250);
    CHECK(RequiredLevel(CLASS_SUMMONER) == 1);
}

namespace
{
// Knight open, Dark Lord locked until level 300, Magic Gladiator locked without a level.
constexpr uint8_t kClassesPacket[] = {0xC2, 0x00, 0x12, 0xF5, 0x11, 3,    4,  1, 0, 0,
                                      16,   0,    0x2C, 0x01, 12,   0,    0,  0};
} // namespace

TEST_CASE("the server's classes decide what is open, locked and unavailable [ui][char-make]")
{
    using namespace GameLogic::CharacterCreation;
    const auto classes = ReadCreatableClasses(kClassesPacket, sizeof(kClassesPacket));
    REQUIRE(classes.has_value());
    REQUIRE(classes->size() == 3);

    constexpr BYTE everyFlag = 0xFF;
    CHECK(GetAvailability(CLASS_KNIGHT, DarkKnight, 0, classes).state == ClassState::Open);
    CHECK(GetAvailability(CLASS_WIZARD, DarkWizard, 0, classes).state == ClassState::Unavailable);
    CHECK(GetAvailability(CLASS_SUMMONER, Summoner, everyFlag, classes).state == ClassState::Unavailable);

    const auto darkLord = GetAvailability(CLASS_DARK_LORD, DarkLord, everyFlag, classes);
    CHECK(darkLord.state == ClassState::Locked);
    CHECK(darkLord.requiredLevel == 300);

    const auto gladiator = GetAvailability(CLASS_DARK, MagicGladiator, 0, classes);
    CHECK(gladiator.state == ClassState::Locked);
    CHECK(gladiator.requiredLevel == 220);
}

TEST_CASE("without the server's classes the unlock flags decide [ui][char-make]")
{
    using namespace GameLogic::CharacterCreation;
    CHECK(GetAvailability(CLASS_WIZARD, DarkWizard, 0, std::nullopt).state == ClassState::Open);
    CHECK(GetAvailability(CLASS_DARK_LORD, DarkLord, 0x02, std::nullopt).state == ClassState::Open);
    CHECK(GetAvailability(CLASS_DARK_LORD, DarkLord, 0, std::nullopt).state == ClassState::Locked);
}

TEST_CASE("a cut message of the server's classes is not read [ui][char-make]")
{
    using GameLogic::CharacterCreation::ReadCreatableClasses;
    CHECK_FALSE(ReadCreatableClasses(kClassesPacket, sizeof(kClassesPacket) - 1).has_value());
    CHECK_FALSE(ReadCreatableClasses(kClassesPacket, 5).has_value());
    CHECK_FALSE(ReadCreatableClasses(nullptr, 0).has_value());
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
