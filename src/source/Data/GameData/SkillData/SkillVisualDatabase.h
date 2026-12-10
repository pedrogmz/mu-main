#pragma once

#include "Data/GameData/SkillData/SkillVisual.h"

#include <utility>

// The skill visuals as the game loaded them (Data/Skills/SkillVisuals.json). Built once at start, after the skill
// table; the renderer resolves its models, textures and effect types from it.
namespace Data::Skills
{
class SkillVisualDatabase
{
public:
    static SkillVisualDatabase& GetInstance()
    {
        static SkillVisualDatabase instance;
        return instance;
    }

    void Build(SkillVisualsData data)
    {
        m_data = std::move(data);
    }

    const SkillVisualsData& Get() const
    {
        return m_data;
    }

private:
    SkillVisualsData m_data;
};
} // namespace Data::Skills

#define g_SkillVisualDatabase Data::Skills::SkillVisualDatabase::GetInstance()
