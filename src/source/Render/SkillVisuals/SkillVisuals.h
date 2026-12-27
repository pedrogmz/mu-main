#pragma once

class CHARACTER;

// The skill visuals in the game (Data/Skills/SkillVisuals.json, docs/skill-data.md "Skill visuals"): what a skill's
// cast shows, and what shows at each target it hit, played when the server reports them, for any caster. Each part of a
// visual draws a model, a sprite or a picture on the ground for a while, or makes particles or plays a sound once.
namespace Render::SkillVisuals
{
// Loads the models, textures and sounds of the visuals and finds the effect types their parts name. Once at start,
// after the skill visuals and the skill table are loaded; a model or texture file that is missing is logged and its
// parts draw nothing.
void LoadAssets();

// Shows the visual the skill's castVisual names, cast by `caster`. `target`: the character it was cast on, or
// nullptr; `targetPoint`: the world position an area skill was aimed at, or nullptr. Nothing for a skill without one.
void Play(int skill, CHARACTER* caster, CHARACTER* target, const float* targetPoint);

// Whether the skill's hitVisual names a visual, which PlayHit shows.
bool HasHitVisual(int skill);

// Shows the skill's hitVisual at `target`, the target number `order` (from 0) of those the cast hit. `previous`: the
// target before it, or nullptr for the first one.
void PlayHit(int skill, CHARACTER* caster, CHARACTER* previous, CHARACTER* target, int order);

// Moves the parts that are showing; each frame, with the effects.
void Move();

// Draws them; each frame, in the effects' pass.
void Render();

// Ends every part that is showing (a map change).
void Clear();
} // namespace Render::SkillVisuals
