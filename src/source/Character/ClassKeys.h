#pragma once

#include "Core/Globals/_enum.h"

namespace UI::CharacterCreation
{
// The name the stylesheets know a base class by ([job=...], [portrait=...]).
constexpr const char* ClassKey(CLASS_TYPE baseClass)
{
    switch (baseClass)
    {
    case CLASS_WIZARD:
        return "wizard";
    case CLASS_KNIGHT:
        return "knight";
    case CLASS_ELF:
        return "elf";
    case CLASS_DARK:
        return "dark";
    case CLASS_DARK_LORD:
        return "dark-lord";
    case CLASS_SUMMONER:
        return "summoner";
    case CLASS_RAGEFIGHTER:
        return "rage-fighter";
    case CLASS_GROWLANCER:
        return "grow-lancer";
    case CLASS_RUNEWIZARD:
        return "rune-wizard";
    case CLASS_ILLUSIONKNIGHT:
        return "illusion-knight";
    default:
        return "";
    }
}
} // namespace UI::CharacterCreation
