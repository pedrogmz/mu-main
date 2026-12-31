#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

// The visuals of the skills (Data/Skills/SkillVisuals.json, docs/skill-data.md "Skill visuals"): what a cast shows,
// as a list of parts that each draw a model, a sprite, a picture on the ground, a ribbon, particles or trails for a
// while, start an effect or play a sound. A skill names its visuals in Skills.json: castVisual for its cast, hitVisual
// for each target it hit.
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
    // A texture of the file's "textures", drawn every frame as a strip along a way: the one the part has just come (a
    // streak behind something that flies), or the whole one to the target (a ray).
    Ribbon,
    // The weapon in its character's right hand, drawn a second time at the part's bone: nearly black, with a texture of
    // the file's "textures" running over it.
    Weapon,
    // Effects of an effect type of the effect catalogue, such as stones or a crater, made once when the part starts.
    Effect,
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
    // In a hit visual, at the part of the caster's last cast of the skill that is its source (VisualPart::source), such
    // as a ball that hits again and again; without one that shows, the part doesn't show either.
    Source,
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

// A texture that is a sheet of pictures, `side` in each row and column, played one after the other.
struct VisualPictures
{
    int side = 1;
    int count = 1;
    double perSecond = 1.0;

    bool operator==(const VisualPictures&) const = default;
};

// VisualPart::bone for a bone taken at random.
constexpr int AnyBone = -1;

struct VisualPart
{
    VisualPartKind kind = VisualPartKind::Model;
    // The model, texture, sprite or particle type the part draws, or the sound it plays.
    std::string asset;
    VisualAnchor anchor = VisualAnchor::Caster;
    // The bone of its character it stands at, by its number, in place of the character's place on the ground; AnyBone for
    // one taken at random when the visual starts, the same for all of its parts.
    std::optional<int> bone;
    // For a model at a bone: another bone of the character, that its upright axis points to, as a flame up the
    // forearm; it takes the place of its angle and spin.
    std::optional<int> pointsTo;
    // For a sprite: how far along the weapon its visual draws again (VisualPartKind::Weapon) it stands, from 0 at the
    // grip to 1 at the tip. It shows only while that weapon does.
    std::optional<double> onWeapon;
    // Whether it moves with its character; else it stays where it started.
    bool follow = false;
    // Whether it goes from the caster to the target over its duration, following the target (a projectile); only for
    // a part at the caster or at the target before.
    bool travel = false;
    // Whether what travels goes to the caster in place of the target, also when the skill was aimed somewhere else.
    bool toCaster = false;
    // How high above the target it ends when it travels, or when it is a ray; as high as its offset when unset.
    std::optional<double> goalHeight;
    // The bone of the target it ends at when it travels, or when it is a ray, by its number.
    std::optional<int> goalBone;
    // How far a part that travels, or a ray, may swing out of its straight way half way there: right, forward, up, at
    // random up to this much either way.
    std::array<double, 3> bend{};
    // Whether it starts when a part that travels at the visual's speed gets to the target; its delay comes on top.
    bool onArrival = false;
    // In a hit visual, whether it shows for the first target of an attack only.
    bool firstOnly = false;
    // Whether the hit visuals of the skill's later hits find it, for their parts at "source".
    bool source = false;
    // Seconds after the cast when it starts, and how many it lives (a sound part, and a particle or trail part without
    // a rate, has no life of its own).
    double delay = 0.0;
    double duration = 1.0;
    // Where it stands from its anchor, turned with the caster's facing: right, forward, up.
    std::array<double, 3> offset{};
    // How fast it moves away from there, in units per second, turned the same way.
    std::array<double, 3> velocity{};
    // How many times faster it moves away each game frame (25 per second).
    double speedUp = 1.0;
    // How it is turned, in degrees, on top of the caster's facing (x, y, z), and how fast it turns, in degrees per
    // second.
    std::array<double, 3> angle{};
    std::array<double, 3> spin{};
    // How fast its offset turns around its anchor, in degrees per second; what a particle or trail part makes turns
    // along.
    double orbit = 0.0;
    // How fast its offset turns around the way it faces, in degrees per second, as in a whirl that goes forward.
    double swirl = 0.0;
    // The point the offset is measured from and turns around, from its anchor: right, forward, up.
    std::array<double, 3> center{};
    // The size of a model, sprite or particle; for a ground part, how many tiles it is wide, for a ribbon, how many
    // units.
    VisualRange scale;
    VisualRange alpha;
    // How many times it appears and fades again over its life; 0 for a part that just shows.
    int pulses = 0;
    std::array<double, 3> color{1.0, 1.0, 1.0};
    // A model drawn glowing (its colors added to what is behind it); sprites, ground parts and particles glow anyway.
    bool glow = false;
    // A part that takes its colors from what is behind it, so it darkens: white makes black, and a color leaves its
    // opposite. For what is drawn every frame: models, sprites, ground parts and ribbons.
    bool subtract = false;
    // A color for each mesh of a model that glows or subtracts, in place of `color`; the meshes after the last one take
    // the last one's.
    std::vector<std::array<double, 3>> meshColors;
    // How many times its own width the texture of a model that glows or subtracts, or of a ribbon, moves along per second.
    double scroll = 0.0;
    // A ribbon: how many seconds of its way it shows, 0 for a ray, the whole way to the target; how many times the
    // texture repeats on it, below 0 when it starts at the front in place of the end; and whether it is two strips that
    // cross, one lying and one upright, in place of one that turns to the camera.
    double tail = 0.0;
    double repeat = 1.0;
    bool cross = false;
    // How far a ribbon's points jump off the way each game frame, as lightning, or how far a model jumps off its place.
    double jitter = 0.0;
    // For a sprite, or a model that glows or subtracts, whose texture is a sheet of pictures.
    VisualPictures pictures;
    // A model's animation keys per game frame (25 per second); 0 shows its first key.
    double animationSpeed = 0.0;
    // A particle, trail or effect part: how many it makes at a time and the type's SubType; for the first two, how many
    // times per second it makes them (0 for once).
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
    // How fast the parts that travel go to the target, in units per second, however far it is, and how many times
    // faster they get each game frame; without a speed they take their own duration.
    double speed = 0.0;
    double speedUp = 1.0;
    // The buff that shows it: it plays again and again on every character that has the buff, without a cast; 0 for none.
    int whileBuff = 0;
    // The monster that shows it: it plays again and again on every monster of this number, as long as it lives; 0 for
    // none.
    int whileMonster = 0;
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
