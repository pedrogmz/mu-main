#pragma once

#include "Data/GameData/Common/LocalizedString.h"
#include "Data/GameData/SkillData/SkillStructs.h"

#include <string>

// One skill of Data/Skills/Skills.json.
namespace Data::Skills
{
// The server's SkillType, as far as the client needs it to cast an attack skill: OpenMU's DirectHit (0),
// AreaSkillAutomaticHits (3) and AreaSkillExplicitTarget (5). A buff skill is cast by its own path.
enum class SkillCastType : BYTE
{
    Direct = 0,
    Area = 3,
    AreaTarget = 5,
};

struct SkillDefinition
{
    int number = 0;
    // The name other data uses for the skill: letters and digits, unique; empty for none.
    std::string name;
    LocalizedString displayName;
    // How the skill hits: a direct hit goes to the target, an area skill to its tile.
    SkillCastType castType = SkillCastType::Direct;
    // Whether the area skill's packet carries the tile it was aimed at; the caster's tile when not.
    bool aimsAtTile = false;
    // The sound every caster plays when the server says the skill was cast, by its SOUND_ name; empty for none.
    std::string castSound;
    // The visual a cast shows (Data/Skills/SkillVisuals.json), by its name; empty for none.
    std::string castVisual;
    // The visual that shows at each target the server says the skill hit (Data/Skills/SkillVisuals.json), by its name;
    // empty for none.
    std::string hitVisual;
    // The skill table's row without its name: the table takes the name from displayName in the display language.
    SKILL_ATTRIBUTE attribute{};
};
} // namespace Data::Skills
