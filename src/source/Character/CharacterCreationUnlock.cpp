#include "CharacterCreationUnlock.h"

#include <algorithm>
#include <iterator>

namespace
{
struct ClassUnlockEntry
{
    CLASS_TYPE baseClass;
    BYTE flag;
    int requiredLevel;
};


// The bits of OpenMU's CharacterCreationUnlockFlags.
constexpr ClassUnlockEntry kClassUnlockEntries[] = {
    {CLASS_SUMMONER, 0x01, 1},         // Summoner
    {CLASS_DARK_LORD, 0x02, 250},      // Dark Lord
    {CLASS_DARK, 0x04, 220},           // Magic Gladiator
    {CLASS_RAGEFIGHTER, 0x08, 150},    // Rage Fighter
    {CLASS_GROWLANCER, 0x10, 200},     // Grow Lancer
    {CLASS_RUNEWIZARD, 0x20, 1},       // Rune Wizard
    {CLASS_ILLUSIONKNIGHT, 0x40, 1},   // Illusion Knight
};

// Offsets of the CreatableCharacterClassesExtended message (C2 header with sub code) and within one of its entries.
constexpr int32_t kCountOffset = 5;
constexpr int32_t kClassesOffset = 6;
constexpr int32_t kClassSize = 4;
constexpr int32_t kUnlockedOffset = 1;
constexpr int32_t kLevelOffset = 2;

const ClassUnlockEntry* FindUnlockEntry(const CLASS_TYPE baseClass)
{
    const auto it = std::find_if(std::begin(kClassUnlockEntries), std::end(kClassUnlockEntries),
                                 [baseClass](const ClassUnlockEntry& entry) { return entry.baseClass == baseClass; });
    return it == std::end(kClassUnlockEntries) ? nullptr : it;
}
} // namespace

namespace GameLogic::CharacterCreation
{
bool IsClassUnlocked(const CLASS_TYPE baseClass, const BYTE unlockFlags)
{
    const ClassUnlockEntry* entry = FindUnlockEntry(baseClass);
    return entry == nullptr || (unlockFlags & entry->flag) != 0;
}

int RequiredLevel(const CLASS_TYPE baseClass)
{
    const ClassUnlockEntry* entry = FindUnlockEntry(baseClass);
    return entry == nullptr ? 0 : entry->requiredLevel;
}

std::optional<std::vector<CreatableClass>> ReadCreatableClasses(const uint8_t* data, const int32_t size)
{
    if (data == nullptr || size < kClassesOffset)
        return std::nullopt;

    const int32_t count = data[kCountOffset];
    if (size < kClassesOffset + count * kClassSize)
        return std::nullopt;

    std::vector<CreatableClass> classes;
    classes.reserve(static_cast<size_t>(count));
    for (int32_t i = 0; i < count; ++i)
    {
        const uint8_t* entry = data + kClassesOffset + i * kClassSize;
        classes.push_back({entry[0], entry[kUnlockedOffset] != 0, entry[kLevelOffset] | (entry[kLevelOffset + 1] << 8)});
    }
    return classes;
}

ClassAvailability GetAvailability(const CLASS_TYPE baseClass, const SERVER_CLASS_TYPE serverClass,
                                  const BYTE unlockFlags,
                                  const std::optional<std::vector<CreatableClass>>& creatableClasses)
{
    if (!creatableClasses)
    {
        return IsClassUnlocked(baseClass, unlockFlags) ? ClassAvailability{}
                                                       : ClassAvailability{ClassState::Locked, RequiredLevel(baseClass)};
    }

    const auto it = std::find_if(creatableClasses->begin(), creatableClasses->end(),
                                 [serverClass](const CreatableClass& entry) { return entry.serverClass == serverClass; });
    if (it == creatableClasses->end())
        return {ClassState::Unavailable, 0};
    if (it->isUnlocked)
        return {};
    return {ClassState::Locked, it->requiredLevel > 0 ? it->requiredLevel : RequiredLevel(baseClass)};
}
} // namespace GameLogic::CharacterCreation
