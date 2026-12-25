#pragma once

#include "Core/Platform/WinCompat.h"
#include "Core/Globals/_enum.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace GameLogic::CharacterCreation
{
// Whether the account may create a character of the class. The classes that need an unlock have a bit in the flags
// the server sends with the character list (CharacterCreationUnlockFlags); every other class is always open.
bool IsClassUnlocked(CLASS_TYPE baseClass, BYTE unlockFlags);

// The level one of the account's characters must reach to unlock the class; 0 for a class that is always open.
// The server decides; this is its default, for the player to read when the server doesn't send the level.
int RequiredLevel(CLASS_TYPE baseClass);

// A class the server lets players create (an entry of OpenMU's CreatableCharacterClassesExtended).
struct CreatableClass
{
    uint8_t serverClass = 0;
    bool isUnlocked = false;
    int requiredLevel = 0; // 0: the server names none
};

// Reads a CreatableCharacterClassesExtended message; nothing if it is shorter than its count says.
std::optional<std::vector<CreatableClass>> ReadCreatableClasses(const uint8_t* data, int32_t size);

enum class ClassState
{
    Open,
    Locked,      // a character of the account has to reach ClassAvailability::requiredLevel first
    Unavailable, // closed on the server for everyone
};

struct ClassAvailability
{
    ClassState state = ClassState::Open;
    int requiredLevel = 0;
};

// What the player can do with the class. Without the server's classes (one that doesn't send them) the unlock
// flags decide, and no class counts as closed.
ClassAvailability GetAvailability(CLASS_TYPE baseClass, SERVER_CLASS_TYPE serverClass, BYTE unlockFlags,
                                  const std::optional<std::vector<CreatableClass>>& creatableClasses);
} // namespace GameLogic::CharacterCreation
