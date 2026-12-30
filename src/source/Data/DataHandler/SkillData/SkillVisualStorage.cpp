#include "stdafx.h"

#include "SkillVisualStorage.h"

#include "Core/Utilities/Log/MuLogger.h"
#include "Data/DataHandler/DataIssueReport.h"
#include "Data/DataHandler/SkillData/SkillStorage.h"
#include "Data/DataHandler/TextFile.h"
#include "Data/GameData/EffectData/EffectTypeCatalogue.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Data/GameData/SkillData/SkillVisualDatabase.h"
#include "Data/GameData/SkillData/SkillVisualsJson.h"
#include "Data/GameData/SkillData/SkillsJson.h"

namespace Data::Skills
{
namespace
{
constexpr const char* SkillVisualsFile = "Data/Skills/SkillVisuals.json";
constexpr std::string_view SkillVisualsLabel = "Skill visuals";
constexpr std::string_view SkillVisualsName = "skill visuals";
constexpr const char* CastVisualKey = "castVisual";
constexpr const char* HitVisualKey = "hitVisual";

void ValidateVisualName(const std::string& visual, const std::string& field, const SkillVisualsData& data,
                        const std::string& skillsSource, std::vector<Items::ItemDataIssue>& issues)
{
    if (!visual.empty() && FindSkillVisual(data, visual) == nullptr)
    {
        issues.push_back({Items::ItemDataIssueSeverity::Fatal, skillsSource, Items::ItemDataIssue::NoItem,
                          Items::ItemDataIssue::NoItem, field,
                          "\"" + visual + "\" is no visual of " + SkillVisualsFile});
    }
}
} // namespace

std::filesystem::path GetSkillVisualsFile()
{
    return SkillVisualsFile;
}

SkillVisualsLoadResult LoadSkillVisualsFile(const std::filesystem::path& file)
{
    SkillVisualsLoadResult result;
    const std::string source = file.generic_string();
    const std::optional<std::string> text = ReadTextFile(file);
    if (!text)
    {
        result.issues.push_back({Items::ItemDataIssueSeverity::Fatal, source, Items::ItemDataIssue::NoItem,
                                 Items::ItemDataIssue::NoItem, "", "could not be read"});
        return result;
    }
    ReadSkillVisualsJson(*text, source, result.data, result.issues);
    const auto isType = [](Effects::EffectKind kind)
    { return [kind](std::string_view name) { return g_EffectTypeCatalogue.FindType(kind, name).has_value(); }; };
    ValidateSkillVisualEffectTypes(result.data,
                                   {.isSprite = isType(Effects::EffectKind::Sprite),
                                    .isParticle = isType(Effects::EffectKind::Particle),
                                    .isJoint = isType(Effects::EffectKind::Joint),
                                    .isEffect = isType(Effects::EffectKind::Effect)},
                                   source, result.issues);
    return result;
}

void ValidateSkillVisualNames(std::span<const SkillDefinition> skills, const SkillVisualsData& data,
                              const std::string& skillsSource, std::vector<Items::ItemDataIssue>& issues)
{
    for (size_t entry = 0; entry < skills.size(); ++entry)
    {
        const SkillDefinition& skill = skills[entry];
        ValidateVisualName(skill.castVisual, SkillField(entry, CastVisualKey), data, skillsSource, issues);
        ValidateVisualName(skill.hitVisual, SkillField(entry, HitVisualKey), data, skillsSource, issues);
    }
}

bool LoadSkillVisuals(std::string& errorMessage)
{
    SkillVisualsLoadResult result = LoadSkillVisualsFile(GetSkillVisualsFile());
    ValidateSkillVisualNames(g_SkillDatabase.GetDefinitions(), result.data, GetSkillsFile().generic_string(),
                             result.issues);
    LogDataIssues(SkillVisualsLabel, result.issues);
    if (Items::HasFatal(result.issues))
    {
        errorMessage = DescribeFatalIssues(SkillVisualsName, GetSkillVisualsFile(), result.issues);
        return false;
    }
    MU_LOG_INFO(mu::log::Get("data"), "Loaded {} skill visuals, {} models and {} textures from {}",
                result.data.visuals.size(), result.data.models.size(), result.data.textures.size(),
                GetSkillVisualsFile().generic_string());
    g_SkillVisualDatabase.Build(std::move(result.data));
    return true;
}
} // namespace Data::Skills
