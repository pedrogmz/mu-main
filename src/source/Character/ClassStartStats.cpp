#include "ClassStartStats.h"

#include <algorithm>
#include <iterator>

namespace
{
struct StartStatsEntry
{
    CLASS_TYPE baseClass;
    GameLogic::Characters::StartStats stats;
};

// The same values the server gives a new character (OpenMU's character class initialization).
constexpr StartStatsEntry kStartStatsEntries[] = {
    {CLASS_WIZARD, {18, 18, 15, 30, 0}},         // Dark Wizard
    {CLASS_KNIGHT, {28, 20, 25, 10, 0}},         // Dark Knight
    {CLASS_ELF, {22, 25, 20, 15, 0}},            // Elf
    {CLASS_DARK, {26, 26, 26, 26, 0}},           // Magic Gladiator
    {CLASS_DARK_LORD, {26, 20, 20, 15, 25}},     // Dark Lord
    {CLASS_SUMMONER, {21, 21, 18, 23, 0}},       // Summoner
    {CLASS_RAGEFIGHTER, {32, 27, 25, 20, 0}},    // Rage Fighter
    {CLASS_GROWLANCER, {30, 30, 25, 24, 0}},     // Grow Lancer
    {CLASS_RUNEWIZARD, {13, 18, 14, 40, 0}},     // Rune Wizard
    {CLASS_ILLUSIONKNIGHT, {25, 28, 15, 10, 0}}, // Illusion Knight
};
} // namespace

namespace GameLogic::Characters
{
StartStats GetStartStats(const CLASS_TYPE baseClass)
{
    const auto it = std::find_if(std::begin(kStartStatsEntries), std::end(kStartStatsEntries),
                                 [baseClass](const StartStatsEntry& entry) { return entry.baseClass == baseClass; });
    return (it != std::end(kStartStatsEntries)) ? it->stats : StartStats{};
}
} // namespace GameLogic::Characters
