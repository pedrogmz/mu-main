#pragma once

#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/GameData/SkillData/SkillVisual.h"

#include <functional>
#include <string>
#include <string_view>
#include <vector>

// Data/Skills/SkillVisuals.json:
//
//   { "formatVersion": 1,
//     "models": [ {"name": "glWrathRing", "file": "Effect/GrowLancer/gl_wratha01.bmd"} ],
//     "textures": [ {"name": "glBrecheRing", "file": "Effect/GrowLancer/gl_breche_ring.jpg"} ],
//     "visuals": [
//       { "name": "wrath", "parts": [
//         {"model": "glWrathRing", "follow": true, "duration": 1.2, "offset": [0, 0, 80], "spin": [0, 0, 240],
//          "scale": [0.6, 1.4], "alpha": [1, 0], "color": [1, 0.4, 0.2], "glow": true},
//         {"ground": "glBrecheRing", "scale": 7.5, "alpha": [1, 0]},
//         {"particle": "spark2", "count": 12},
//         {"sound": "SOUND_GROWLANCER_WRATH", "delay": 0.3} ] } ] }
//
// See docs/skill-data.md "Skill visuals" for the fields.
namespace Data::Skills
{
constexpr int SkillVisualsFormatVersion = 1;

// Reads the file into `data`. A part, visual or file entry with a wrong value is a fatal problem and left out; an
// unknown field is a warning.
void ReadSkillVisualsJson(std::string_view text, const std::string& source, SkillVisualsData& data,
                          std::vector<Items::ItemDataIssue>& issues);

// The text of the file: the entries in their order, each file entry and each part on a line of its own, the fields
// in a fixed order and the ones with their default value left out.
std::string WriteSkillVisualsJson(const SkillVisualsData& data);

// Whether the effect catalogue has a type of that name, for each kind of type the parts name.
struct EffectTypeLookups
{
    using Exists = std::function<bool(std::string_view name)>;

    Exists isSprite;
    Exists isParticle;
    Exists isJoint;
    Exists isEffect;
};

// The parts that name a type of the effect catalogue: a sprite that is no texture of the file must be a sprite type,
// a particle a particle type, a trail a joint type and an effect an effect type; anything else is a fatal problem.
void ValidateSkillVisualEffectTypes(const SkillVisualsData& data, const EffectTypeLookups& types,
                                    const std::string& source, std::vector<Items::ItemDataIssue>& issues);

// The visual of that name, or nullptr.
const SkillVisual* FindSkillVisual(const SkillVisualsData& data, std::string_view name);
} // namespace Data::Skills
