#pragma once

class OBJECT;

// The sounds of the skills' casts, which Data/Skills/Skills.json names per skill (castSound, docs/skill-data.md).
namespace Audio::SkillCastSounds
{
// Loads the sounds the skills' casts play; after the skill table is loaded.
void Load();

// Plays the cast sound of the skill for its caster, when the server says the skill was cast; nothing for a skill
// without one.
void Play(int skill, OBJECT* caster);
} // namespace Audio::SkillCastSounds
