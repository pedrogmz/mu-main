#pragma once

#include <array>
#include <optional>
#include <string>

typedef struct tagITEM ITEM;

// The rarities a Jewel of Mystery gives a piece of equipment. The server decides them and their effects; the client
// shows them and applies the few which change what it draws or checks. An item sends each rarity as its number and its
// roll, 1 to 100, from which both sides compute the same value (OpenMU's ItemRarityDefinition).
namespace GameLogic::Items
{
// The numbers of the rarities the client itself knows (ItemRarityTexts.h has all of them).
enum class ItemRarityKind : int
{
    SkillSwellLife = 8,
    SkillSoulBarrier = 9,
    SkillGreaterDamage = 10,
    SkillGreaterDefense = 11,
    SkillHeal = 16,
    Chromatic = 128,
    Lightness = 138,
    Dexterity = 139,
};

// How good the roll of a rarity is. A rarity without a value is Unique.
enum class ItemRarityGrade
{
    Unique,
    Common,
    Rare,
    Epic,
    Legendary,
    Mythic,
};

// The value of a rarity in tenths, from its range in tenths and its roll.
int ItemRarityValueInTenths(int minimumTenths, int maximumTenths, int roll);

ItemRarityGrade ItemRarityGradeOf(int number, int roll);

// The sum of the values of `kind` on the item, without the tenths; 0 when it does not have it.
int ItemRarityValue(const ITEM& item, ItemRarityKind kind);

// Whether the item has a rarity with a value, which a Jewel of Rebirth can change.
bool HasRerollableRarity(const ITEM& item);

bool HasRarity(const ITEM& item, ItemRarityKind kind);

// Whether an item the hero wears grants the skill by its rarity: it can then be cast by every class, without the
// strength, agility or energy it asks for otherwise.
bool IsSkillGrantedToHero(int skill);

// The color (red, green and blue, 0 to 1) in which an item is drawn: the dye of a Chromatic item. Nothing for all
// others.
std::optional<std::array<float, 3>> ItemTintOf(const ITEM& item);

// Writes the item's rarities to the shared tooltip lines (TextList) from the line `textNum` on, and counts its half
// height lines in SkipNum. Returns the number of lines written so far.
int AttachItemRarityTooltip(const ITEM& item, int textNum, int& skipNum);
} // namespace GameLogic::Items
