#pragma once

#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/GameData/SkillData/SkillDefinition.h"
#include "Data/GameData/SkillData/SkillVisual.h"

#include <filesystem>
#include <span>
#include <string>
#include <vector>

// Reads Data/Skills/SkillVisuals.json and keeps the skill visuals (g_SkillVisualDatabase).
namespace Data::Skills
{
// "Data/Skills/SkillVisuals.json", from the game folder.
std::filesystem::path GetSkillVisualsFile();

struct SkillVisualsLoadResult
{
    SkillVisualsData data;
    std::vector<Items::ItemDataIssue> issues;
};

// Reads the file as the game does: its problems, and the parts that name an effect type the effect catalogue
// (g_EffectTypeCatalogue) does not have.
SkillVisualsLoadResult LoadSkillVisualsFile(const std::filesystem::path& file);

// A skill whose castVisual or hitVisual names no visual of `data` is a fatal problem of the skill file `skillsSource`.
void ValidateSkillVisualNames(std::span<const SkillDefinition> skills, const SkillVisualsData& data,
                              const std::string& skillsSource, std::vector<Items::ItemDataIssue>& issues);

// At start, after the skill table and the effect catalogue: the file into g_SkillVisualDatabase, its problems
// and the skills' castVisual and hitVisual checked and logged. False, with `errorMessage`, on fatal ones.
bool LoadSkillVisuals(std::string& errorMessage);
} // namespace Data::Skills
