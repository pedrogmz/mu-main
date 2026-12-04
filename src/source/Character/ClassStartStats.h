#pragma once

#include "Core/Platform/WinCompat.h"
#include "Core/Globals/_enum.h"

namespace GameLogic::Characters
{
// The stats a new character of a class starts with.
struct StartStats
{
    WORD strength;
    WORD agility;
    WORD vitality;
    WORD energy;
    WORD command;
};

// The start stats of the base class; all zero for a class without any.
StartStats GetStartStats(CLASS_TYPE baseClass);
} // namespace GameLogic::Characters
