#include "CharacterCreationUnlock.h"

#include <algorithm>
#include <iterator>

namespace
{
struct ClassUnlockEntry
{
    CLASS_TYPE baseClass;
    BYTE flag;
};

// The bits of OpenMU's CharacterCreationUnlockFlags.
constexpr ClassUnlockEntry kClassUnlockEntries[] = {
    {CLASS_SUMMONER, 0x01},       // Summoner
    {CLASS_DARK_LORD, 0x02},      // Dark Lord
    {CLASS_DARK, 0x04},           // Magic Gladiator
    {CLASS_RAGEFIGHTER, 0x08},    // Rage Fighter
    {CLASS_GROWLANCER, 0x10},     // Grow Lancer
    {CLASS_RUNEWIZARD, 0x20},     // Rune Wizard
    {CLASS_ILLUSIONKNIGHT, 0x40}, // Illusion Knight
};
} // namespace

namespace GameLogic::CharacterCreation
{
bool IsClassUnlocked(const CLASS_TYPE baseClass, const BYTE unlockFlags)
{
    const auto it = std::find_if(std::begin(kClassUnlockEntries), std::end(kClassUnlockEntries),
                                 [baseClass](const ClassUnlockEntry& entry) { return entry.baseClass == baseClass; });
    if (it == std::end(kClassUnlockEntries))
        return true;

    return (unlockFlags & it->flag) != 0;
}
} // namespace GameLogic::CharacterCreation
