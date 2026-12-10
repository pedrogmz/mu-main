#include "stdafx.h"

#include "SkillCastSounds.h"

#include "Audio/DSPlaySound.h"
#include "Data/GameData/SkillData/SkillDatabase.h"

namespace Audio::SkillCastSounds
{
void Load()
{
    for (const ESound sound : g_SkillDatabase.CastSounds())
    {
        LoadGameSound(sound);
    }
}

void Play(int skill, OBJECT* caster)
{
    const std::optional<ESound> sound = g_SkillDatabase.CastSound(skill);
    if (!sound)
    {
        return;
    }
    PlayBuffer(*sound, caster);
}
} // namespace Audio::SkillCastSounds
