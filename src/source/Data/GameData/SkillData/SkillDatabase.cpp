#include "stdafx.h"

#include "SkillDatabase.h"

#include "Audio/SoundIds.h"
#include "Core/Utilities/StringUtils.h"

#include <algorithm>
#include <string>
#include <utility>

namespace Data::Skills
{
namespace
{
// The name as the row holds it: at most MAX_SKILL_NAME - 1 units, a UTF-16 surrogate pair kept whole.
std::wstring RowName(const std::string& text)
{
    std::wstring name = StringUtils::NarrowToWide(text);
    if (name.size() < MAX_SKILL_NAME)
    {
        return name;
    }
    size_t length = MAX_SKILL_NAME - 1;
    if (name[length - 1] >= 0xD800 && name[length - 1] <= 0xDBFF)
    {
        --length;
    }
    name.resize(length);
    return name;
}
} // namespace

const SKILL_ATTRIBUTE SkillDatabase::EmptyRow{};

SkillDatabase& SkillDatabase::GetInstance()
{
    static SkillDatabase instance;
    return instance;
}

void SkillDatabase::Build(std::span<const SkillDefinition> skills, std::string_view locale)
{
    int highest = -1;
    for (const SkillDefinition& skill : skills)
    {
        highest = std::max(highest, skill.number);
    }
    m_rows.assign(static_cast<size_t>(highest + 1), SKILL_ATTRIBUTE{});
    m_castTypes.assign(static_cast<size_t>(highest + 1), 0);
    m_aimsAtTile.assign(static_cast<size_t>(highest + 1), 0);
    m_castSoundNames.assign(static_cast<size_t>(highest + 1), std::string{});
    m_castSounds.assign(static_cast<size_t>(highest + 1), std::nullopt);
    m_castVisuals.assign(static_cast<size_t>(highest + 1), std::string{});
    m_hitVisuals.assign(static_cast<size_t>(highest + 1), std::string{});
    m_names.assign(static_cast<size_t>(highest + 1), LocalizedString{});
    m_ids.assign(static_cast<size_t>(highest + 1), std::string{});
    for (const SkillDefinition& skill : skills)
    {
        m_rows[skill.number] = skill.attribute;
        m_castTypes[skill.number] = static_cast<BYTE>(skill.castType);
        m_aimsAtTile[skill.number] = skill.aimsAtTile ? 1 : 0;
        m_castSoundNames[skill.number] = skill.castSound;
        m_castSounds[skill.number] = Audio::SoundIds::Find(skill.castSound);
        m_castVisuals[skill.number] = skill.castVisual;
        m_hitVisuals[skill.number] = skill.hitVisual;
        m_names[skill.number] = skill.displayName;
        m_ids[skill.number] = skill.name;
    }
    m_locale = locale;
    FillNames();
}

void SkillDatabase::SetDisplayLocale(std::string_view locale)
{
    m_locale = locale;
    FillNames();
}

void SkillDatabase::FillNames()
{
    for (size_t skill = 0; skill < m_rows.size(); ++skill)
    {
        const std::wstring name = RowName(m_names[skill].Get(m_locale));
        std::fill(std::begin(m_rows[skill].Name), std::end(m_rows[skill].Name), L'\0');
        std::copy(name.begin(), name.end(), m_rows[skill].Name);
    }
}

void SkillDatabase::Swap(int first, int second)
{
    if (Find(first) == nullptr || Find(second) == nullptr)
    {
        return;
    }
    std::swap(m_rows[first], m_rows[second]);
    std::swap(m_castTypes[first], m_castTypes[second]);
    std::swap(m_aimsAtTile[first], m_aimsAtTile[second]);
    std::swap(m_castSoundNames[first], m_castSoundNames[second]);
    std::swap(m_castSounds[first], m_castSounds[second]);
    std::swap(m_castVisuals[first], m_castVisuals[second]);
    std::swap(m_hitVisuals[first], m_hitVisuals[second]);
    std::swap(m_names[first], m_names[second]);
    std::swap(m_ids[first], m_ids[second]);
}

std::vector<SkillDefinition> SkillDatabase::GetDefinitions() const
{
    std::vector<SkillDefinition> skills;
    for (size_t number = 0; number < m_rows.size(); ++number)
    {
        const SKILL_ATTRIBUTE& row = m_rows[number];
        if (!Has(static_cast<int>(number)))
        {
            continue;
        }
        SkillDefinition skill;
        skill.number = static_cast<int>(number);
        skill.name = m_ids[number];
        skill.displayName = m_names[number];
        skill.castType = static_cast<SkillCastType>(m_castTypes[number]);
        skill.aimsAtTile = m_aimsAtTile[number] != 0;
        skill.castSound = m_castSoundNames[number];
        skill.castVisual = m_castVisuals[number];
        skill.hitVisual = m_hitVisuals[number];
        // A name the table cut is unchanged unless the editor changed it.
        if (row.Name != RowName(skill.displayName.Get(m_locale)))
        {
            skill.displayName.Set(m_locale, StringUtils::WideToNarrow(row.Name));
        }
        skill.attribute = row;
        std::fill(std::begin(skill.attribute.Name), std::end(skill.attribute.Name), L'\0');
        skills.push_back(std::move(skill));
    }
    return skills;
}

std::vector<ESound> SkillDatabase::CastSounds() const
{
    std::vector<ESound> sounds;
    for (const std::optional<ESound>& sound : m_castSounds)
    {
        if (sound && std::find(sounds.begin(), sounds.end(), *sound) == sounds.end())
        {
            sounds.push_back(*sound);
        }
    }
    return sounds;
}

std::vector<SKILL_ATTRIBUTE> SkillDatabase::Replace(std::vector<SKILL_ATTRIBUTE> rows)
{
    std::swap(m_rows, rows);
    m_castTypes.assign(m_rows.size(), 0);
    m_aimsAtTile.assign(m_rows.size(), 0);
    m_castSoundNames.assign(m_rows.size(), std::string{});
    m_castSounds.assign(m_rows.size(), std::nullopt);
    m_castVisuals.assign(m_rows.size(), std::string{});
    m_hitVisuals.assign(m_rows.size(), std::string{});
    m_names.assign(m_rows.size(), LocalizedString{});
    m_ids.assign(m_rows.size(), std::string{});
    return rows;
}
} // namespace Data::Skills
