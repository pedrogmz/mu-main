#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

// The visuals of the skills (Data/Skills/SkillVisuals.json, docs/skill-data.md "Skill visuals"): what a cast shows,
// as a list of parts that each draw a model, a sprite, a picture on the ground, particles or trails for a while, or
// play a sound. A skill names its visuals in Skills.json: castVisual for its cast, hitVisual for each target it hit.
namespace Data::Skills
{
// What a part draws.
enum class VisualPartKind
{
    // A model of the file's "models", drawn every frame while the part lives.
    Model,
    // A texture of the file's "textures" or a sprite type of the effect catalogue, drawn every frame facing the
    // camera.
    Sprite,
    // Particles of a particle type of the effect catalogue, made when the part starts and, with a rate, again and again
    // while it lives.
    Particle,
    // Trails, streaks of light that fly on their own, of a joint type of the effect catalogue; made as particles are.
    Trail,
    // A texture of the file's "textures", drawn every frame flat on the ground, over its slopes.
    Ground,
    // A sound, by its SOUND_ name, played once when the part starts.
    Sound,
};

// Where a part stands.
enum class VisualAnchor
{
    // At the character who cast the skill.
    Caster,
    // At the skill's target: the character it was cast on, else the tile an area skill was aimed at, else the caster.
    Target,
    // In a hit visual, at the target hit before this one, so an effect can jump from target to target; for the first
    // target, and in a cast visual, at the caster.
    Previous,
};

// A value that goes from `from` to `to` over a part's life, in a straight line; the same at both ends for a constant.
// With a `middle`, it goes to that by half of the life, and from there to `to`.
struct VisualRange
{
    double from = 1.0;
    double to = 1.0;
    std::optional<double> middle;

    bool operator==(const VisualRange&) const = default;
};

// A model or texture file of the visuals, by the name the parts use.
struct VisualAsset
{
    std::string name;
    // From the game folder's Data, with forward slashes: "Effect/GrowLancer/gl_wratha01.bmd". A model's textures are
    // looked for in its folder.
    std::string file;

    bool operator==(const VisualAsset&) const = default;
};

struct VisualPart
{
    VisualPartKind kind = VisualPartKind::Model;
    // The model, texture, sprite or particle type the part draws, or the sound it plays.
    std::string asset;
    VisualAnchor anchor = VisualAnchor::Caster;
    // Whether it moves with its character; else it stays where it started.
    bool follow = false;
    // Whether it goes from the caster to the target over its duration, following the target (a projectile); only for
    // a part at the caster or at the target before.
    bool travel = false;
    // Seconds after the cast when it starts, and how many it lives (a sound part, and a particle or trail part without
    // a rate, has no life of its own).
    double delay = 0.0;
    double duration = 1.0;
    // Where it stands from its anchor, turned with the caster's facing: right, forward, up.
    std::array<double, 3> offset{};
    // How fast it moves away from there, in units per second, turned the same way.
    std::array<double, 3> velocity{};
    // How it is turned, in degrees, on top of the caster's facing (x, y, z), and how fast it turns, in degrees per
    // second.
    std::array<double, 3> angle{};
    std::array<double, 3> spin{};
    // How fast its offset turns around its anchor, in degrees per second; what a particle or trail part makes turns
    // along.
    double orbit = 0.0;
    // The size of a model, sprite or particle; for a ground part, how many tiles it is wide.
    VisualRange scale;
    VisualRange alpha;
    std::array<double, 3> color{1.0, 1.0, 1.0};
    // A model drawn glowing (its colors added to what is behind it); sprites, ground parts and particles glow anyway.
    bool glow = false;
    // A model's animation keys per game frame (25 per second); 0 shows its first key.
    double animationSpeed = 0.0;
    // A particle or trail part: how many it makes at a time, the type's SubType, and how many times per second it makes
    // them (0 for once).
    int count = 1;
    int subType = 0;
    double rate = 0.0;
    // How far from the part's place each particle or trail may start, and how far from its angle it may be turned, in
    // degrees: at random, up to this much either way on each axis.
    std::array<double, 3> spread{};
    std::array<double, 3> angleSpread{};
    // Whether each of them starts at a bone of the part's character, taken at random, instead of at the part's place.
    // A sprite goes to another bone each game frame.
    bool atBones = false;

    bool operator==(const VisualPart&) const = default;
};

struct SkillVisual
{
    std::string name;
    // In a hit visual, how many seconds later each target's parts start than those of the target before.
    double hitDelay = 0.0;
    // How much each point of the hero's attack speed shortens the parts' delays: they are divided by 1 plus the speed
    // times this, as an attack animation gets faster.
    double attackSpeedUp = 0.0;
    std::vector<VisualPart> parts;

    bool operator==(const SkillVisual&) const = default;
};

struct SkillVisualsData
{
    std::vector<VisualAsset> models;
    std::vector<VisualAsset> textures;
    std::vector<SkillVisual> visuals;

    bool operator==(const SkillVisualsData&) const = default;
};
} // namespace Data::Skills
