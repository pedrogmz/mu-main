#pragma once

#include "Core/Platform/WinCompat.h"
#include "Core/Globals/_enum.h"

namespace GameLogic::CharacterCreation
{
// Whether the account may create a character of the class. The classes that need an unlock have a bit in the flags
// the server sends with the character list (CharacterCreationUnlockFlags); every other class is always open.
bool IsClassUnlocked(CLASS_TYPE baseClass, BYTE unlockFlags);
} // namespace GameLogic::CharacterCreation
