#pragma once

#include "Audio/DSPlaySound.h"
#include "Data/GameData/Common/LocalizedString.h"
#include "Data/GameData/SkillData/SkillDefinition.h"
#include "Data/GameData/SkillData/SkillNumber.h"
#include "Data/GameData/SkillData/SkillStructs.h"

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Data::Skills
{
// The skill table in memory (Data/Skills/Skills.json): one row per skill number up to the highest one the data has.
// Lookups index the table by skill number, so they cost the same as reading an array. The rows' names are in the
// display language.
class SkillDatabase
{
public:
    static SkillDatabase& GetInstance();

    // Replaces the table with the skills, their names in `locale`.
    void Build(std::span<const SkillDefinition> skills, std::string_view locale);
    // The names in another language.
    void SetDisplayLocale(std::string_view locale);
    const std::string& GetDisplayLocale() const
    {
        return m_locale;
    }

    // The row of that skill number, or nullptr past the end of the table.
    const SKILL_ATTRIBUTE* Find(int skill) const
    {
        return skill >= 0 && skill < Count() ? &m_rows[skill] : nullptr;
    }

    // Like Find, but a number past the end reads as an empty row (no name, every field zero).
    const SKILL_ATTRIBUTE& Get(int skill) const
    {
        const SKILL_ATTRIBUTE* row = Find(skill);
        return row != nullptr ? *row : EmptyRow;
    }

    // How the skill hits, for the packet its cast sends; a direct hit past the table.
    SkillCastType CastType(int skill) const
    {
        return skill >= 0 && skill < Count() ? static_cast<SkillCastType>(m_castTypes[skill]) : SkillCastType::Direct;
    }

    // Whether the area skill is sent with the tile it was aimed at instead of the caster's.
    bool AimsAtTile(int skill) const
    {
        return skill >= 0 && skill < Count() && m_aimsAtTile[skill] != 0;
    }

    // The sound a cast of the skill plays (Skills.json's castSound); none past the table or for a skill without one.
    std::optional<ESound> CastSound(int skill) const
    {
        return skill >= 0 && skill < Count() ? m_castSounds[skill] : std::nullopt;
    }

    // The sounds the skills' casts play, each once, for loading them with the game's sounds.
    std::vector<ESound> CastSounds() const;

    // The name of the visual a cast of the skill shows (Skills.json's castVisual); empty past the table or for none.
    const std::string& CastVisual(int skill) const
    {
        static const std::string None;
        return skill >= 0 && skill < Count() ? m_castVisuals[skill] : None;
    }

    // The name of the visual that shows at each target the skill hit (Skills.json's hitVisual); empty past the table or
    // for none.
    const std::string& HitVisual(int skill) const
    {
        static const std::string None;
        return skill >= 0 && skill < Count() ? m_hitVisuals[skill] : None;
    }

    // Whether the number has a skill: a row with a name. A number below Count() without one reads as an empty row.
    bool Has(int skill) const
    {
        const SKILL_ATTRIBUTE* row = Find(skill);
        return row != nullptr && row->Name[0] != L'\0';
    }

    int Count() const
    {
        return static_cast<int>(m_rows.size());
    }

    // For the skill editor, which changes rows in place.
    std::span<SKILL_ATTRIBUTE> GetRows()
    {
        return m_rows;
    }

    // The skill editor's move of a skill to another number: the two rows and their names change places.
    void Swap(int first, int second);

    // The skills as the rows have them now, the rows with a name: a changed name is the display language's text.
    std::vector<SkillDefinition> GetDefinitions() const;

    // Replaces the table with rows numbered from 0, without names in other languages, and returns the previous rows.
    std::vector<SKILL_ATTRIBUTE> Replace(std::vector<SKILL_ATTRIBUTE> rows);

private:
    static const SKILL_ATTRIBUTE EmptyRow;

    void FillNames();

    std::vector<SKILL_ATTRIBUTE> m_rows;
    // By skill number: the server's SkillType (SkillCastType); 0 for a number without a skill.
    std::vector<BYTE> m_castTypes;
    // By skill number: 1 for an area skill that is sent with the tile it was aimed at.
    std::vector<BYTE> m_aimsAtTile;
    // By skill number: the castSound's SOUND_ name, as the file has it, and its id; empty and none for no sound.
    std::vector<std::string> m_castSoundNames;
    std::vector<std::optional<ESound>> m_castSounds;
    // By skill number: the castVisual's name; empty for none.
    std::vector<std::string> m_castVisuals;
    // By skill number: the hitVisual's name; empty for none.
    std::vector<std::string> m_hitVisuals;
    // By skill number: the name in every language; empty for a number without a skill.
    std::vector<LocalizedString> m_names;
    // By skill number: the name other data uses (SkillDefinition::name); empty for none.
    std::vector<std::string> m_ids;
    std::string m_locale{LocalizedString::NeutralLocale};
};
} // namespace Data::Skills

#define g_SkillDatabase Data::Skills::SkillDatabase::GetInstance()
