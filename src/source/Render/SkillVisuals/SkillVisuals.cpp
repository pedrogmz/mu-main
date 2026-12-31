#include "stdafx.h"

#include "SkillVisuals.h"

#include "SkillVisualMotion.h"
#include "SkillVisualRibbon.h"

#include "Audio/DSPlaySound.h"
#include "Audio/SoundIds.h"
#include "Audio/SoundPlaces.h"
#include "Camera/CameraState.h"
#include "Core/Utilities/Log/MuLogger.h"
#include "Core/Utilities/Random.h"
#include "Data/DataHandler/LoadData.h"
#include "Data/GameData/Common/DataPaths.h"
#include "Data/GameData/EffectData/EffectTypeCatalogue.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Data/GameData/SkillData/SkillVisualDatabase.h"
#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzObject.h"
#include "Render/Effects/EffectDraw.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Renderer/RenderUtils.h"
#include "Render/Sprites/GlobalBitmap.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Render/Textures/ZzzOpenglUtil.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace Render::SkillVisuals
{
namespace
{
using Data::Skills::SkillVisual;
using Data::Skills::VisualAnchor;
using Data::Skills::VisualAsset;
using Data::Skills::VisualPart;
using Data::Skills::VisualPartKind;

// How many parts can show at once; a cast that finds no free place shows the parts that fit.
constexpr size_t MaxInstances = 768;
constexpr double MillisecondsPerSecond = 1000.0;
// The game frames per second the models' animation speeds count in.
constexpr double AnimationFramesPerSecond = 25.0;
// The longest a part flies at the visual's speed, and the shortest, in seconds.
constexpr double LongestFlight = 5.0;
constexpr double ShortestFlight = 0.04;
// The radius the frustum test gives a part, as the effects have.
constexpr float VisibleRange = 400.f;
constexpr float TileCenter = 0.5f;
// How many milliseconds late a part still makes particles or trails; after a longer stop, such as a tab in the
// background, it leaves out what it missed.
constexpr double LongestCatchUp = 200.0;
// What the loader names a missing texture.
constexpr GLuint NoTexture = BITMAP_UNKNOWN;

// A part with what it draws found: a model slot, a texture or sprite type, a particle, joint or effect type, or a sound.
struct ResolvedPart
{
    const VisualPart* part = nullptr;
    int type = -1;
};

// A part that is showing, or waiting for its delay.
struct Instance
{
    bool live = false;
    const ResolvedPart* resolved = nullptr;
    CHARACTER* anchor = nullptr;
    int anchorKey = 0;
    // The bone of the anchor it stands at, -1 for its place on the ground.
    int bone = -1;
    vec3_t base{};
    // Where a part that travels goes: the target character while it is the same one, else the point it was at.
    CHARACTER* goal = nullptr;
    int goalKey = 0;
    vec3_t goalBase{};
    float facing = 0.f;
    // Whose cast of which skill it shows: hit visuals find a source part by them.
    int casterKey = 0;
    int skill = -1;
    // The visual it plays for as long as its character has a buff or is a monster, or -1.
    int lastingVisual = -1;
    // How far it swings out half way to its goal (right, forward, up), and how many times faster it gets each game
    // frame on the way.
    vec3_t bend{};
    double travelSpeedUp = 1.0;
    double start = 0.0;
    double end = 0.0;
    // When a part with a rate makes its next particles or trails, or a sprite at the bones goes to another.
    double nextMake = 0.0;
    // The bone's place a sprite at the bones shows at, once it has found one.
    bool atBone = false;
    // How far a model has jumped off its place.
    vec3_t jump{};
    vec3_t bonePlace{};
    // The values Move gives a sprite or a ground part for Render, once it has moved.
    bool pictureReady = false;
    vec3_t position{};
    vec3_t light{};
    float scale = 1.f;
    float rotation = 0.f;
    OBJECT object;
};

// By visual, in the file's order: its resolved parts.
std::vector<std::vector<ResolvedPart>> s_visuals;
// What a visual has besides its parts, as SkillVisual has it.
struct VisualTiming
{
    double hitDelay = 0.0;
    double attackSpeedUp = 0.0;
    double speed = 0.0;
    double speedUp = 1.0;
    int whileBuff = 0;
    int whileMonster = 0;
};

// By visual.
std::vector<VisualTiming> s_timings;
// By skill number: the visual its cast shows, and the one each target it hit shows, or -1.
std::vector<int> s_castVisuals;
std::vector<int> s_hitVisuals;
// The visuals that show for as long as a character has a buff or is a monster.
std::vector<int> s_lastingVisuals;
std::array<Instance, MaxInstances> s_instances;

// Where a weapon drawn again was last drawn, for the sprites that stand on it.
struct DrawnWeapon
{
    double time = 0.0;
    vec3_t grip{};
    vec3_t tip{};
};

// By the key of the character that holds it.
std::unordered_map<int, DrawnWeapon> s_drawnWeapons;

// "Effect/GrowLancer/gl_wratha01.bmd" -> the loader's folder "Data\Effect\GrowLancer\", the texture folder
// "Effect\GrowLancer\" and the name "gl_wratha01".
struct ModelFile
{
    std::wstring folder;
    std::wstring textureFolder;
    std::wstring name;
};

ModelFile SplitModelFile(const std::string& file)
{
    const std::wstring path = Data::Paths::ToLoaderPath(file);
    const size_t slash = path.find_last_of(L'\\');
    const std::wstring folder = slash == std::wstring::npos ? std::wstring() : path.substr(0, slash + 1);
    std::wstring name = slash == std::wstring::npos ? path : path.substr(slash + 1);
    name = name.substr(0, name.find_last_of(L'.'));
    return {L"Data\\" + folder, folder, name};
}

std::vector<int> LoadModels(const std::vector<VisualAsset>& models)
{
    constexpr int capacity = MODEL_SKILL_VISUAL_END - MODEL_SKILL_VISUAL_BEGIN;
    std::vector<int> slots;
    for (size_t i = 0; i < models.size(); ++i)
    {
        if (static_cast<int>(i) >= capacity)
        {
            MU_LOG_ERROR(mu::log::Get("data"), "Skill visuals: more than {} models; {} and the ones after it are not loaded",
                         capacity, models[i].name);
            slots.push_back(-1);
            continue;
        }
        const int slot = MODEL_SKILL_VISUAL_BEGIN + static_cast<int>(i);
        const ModelFile file = SplitModelFile(models[i].file);
        const bool loaded = gLoadData.AccessModel(slot, file.folder.c_str(), file.name.c_str(), -1, true);
        if (!loaded)
        {
            MU_LOG_WARN(mu::log::Get("data"), "Skill visuals: model {} ({}) is not in the game folder; its parts draw nothing",
                        models[i].name, models[i].file);
            slots.push_back(-1);
            continue;
        }
        gLoadData.OpenTexture(slot, file.textureFolder.c_str());
        slots.push_back(slot);
    }
    return slots;
}

// Whether a ribbon or a weapon draws the texture, which can then repeat and move along it.
bool RunsAlongPart(const Data::Skills::SkillVisualsData& data, const std::string& texture)
{
    const auto draws = [&texture](const VisualPart& part)
    {
        const bool runs = part.kind == VisualPartKind::Ribbon || part.kind == VisualPartKind::Weapon;
        return runs && part.asset == texture;
    };
    return std::ranges::any_of(data.visuals, [&draws](const SkillVisual& visual)
                               { return std::ranges::any_of(visual.parts, draws); });
}

std::vector<int> LoadTextures(const Data::Skills::SkillVisualsData& data)
{
    std::vector<int> indices;
    for (const VisualAsset& texture : data.textures)
    {
        const GLuint index = Bitmaps.LoadImage(Data::Paths::ToLoaderPath("Data/" + texture.file), GL_LINEAR,
                                               RunsAlongPart(data, texture.name) ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        if (index == NoTexture)
        {
            MU_LOG_WARN(mu::log::Get("data"), "Skill visuals: texture {} ({}) is not in the game folder; its parts draw nothing",
                        texture.name, texture.file);
        }
        indices.push_back(index == NoTexture ? -1 : static_cast<int>(index));
    }
    return indices;
}

// The sound of a part, loaded; -1 for a name that is no sound.
int LoadSound(const std::string& name)
{
    const std::optional<ESound> sound = Audio::SoundIds::Find(name);
    if (!sound)
    {
        return -1;
    }
    LoadGameSound(*sound);
    return static_cast<int>(*sound);
}

// The number a part draws: its model slot, texture or sprite type, particle, joint or effect type or sound; -1 when it
// has none.
int ResolveType(const VisualPart& part, const Data::Skills::SkillVisualsData& data, const std::vector<int>& modelSlots,
                const std::vector<int>& textureIndices)
{
    const auto indexOf = [&part](const std::vector<VisualAsset>& assets) -> std::optional<size_t>
    {
        const auto found = std::ranges::find(assets, part.asset, &VisualAsset::name);
        return found == assets.end() ? std::nullopt : std::optional<size_t>(found - assets.begin());
    };
    switch (part.kind)
    {
    case VisualPartKind::Model:
    {
        const std::optional<size_t> model = indexOf(data.models);
        return model ? modelSlots[*model] : -1;
    }
    case VisualPartKind::Ground:
    case VisualPartKind::Ribbon:
    case VisualPartKind::Weapon:
    {
        const std::optional<size_t> texture = indexOf(data.textures);
        return texture ? textureIndices[*texture] : -1;
    }
    case VisualPartKind::Sound:
        return LoadSound(part.asset);
    case VisualPartKind::Sprite:
    {
        if (const std::optional<size_t> texture = indexOf(data.textures))
        {
            return textureIndices[*texture];
        }
        return g_EffectTypeCatalogue.FindType(Data::Effects::EffectKind::Sprite, part.asset).value_or(-1);
    }
    case VisualPartKind::Trail:
        return g_EffectTypeCatalogue.FindType(Data::Effects::EffectKind::Joint, part.asset).value_or(-1);
    case VisualPartKind::Effect:
        return g_EffectTypeCatalogue.FindType(Data::Effects::EffectKind::Effect, part.asset).value_or(-1);
    case VisualPartKind::Particle:
    default:
        return g_EffectTypeCatalogue.FindType(Data::Effects::EffectKind::Particle, part.asset).value_or(-1);
    }
}

// The visual's place in the file's list; -1 for no name or none of that name.
int VisualIndex(const Data::Skills::SkillVisualsData& data, const std::string& name)
{
    const auto found = std::ranges::find(data.visuals, name, &SkillVisual::name);
    return found != data.visuals.end() ? static_cast<int>(found - data.visuals.begin()) : -1;
}

void ResolveSkills(const Data::Skills::SkillVisualsData& data)
{
    s_castVisuals.clear();
    s_hitVisuals.clear();
    for (int skill = 0; skill < g_SkillDatabase.Count(); ++skill)
    {
        s_castVisuals.push_back(VisualIndex(data, g_SkillDatabase.CastVisual(skill)));
        s_hitVisuals.push_back(VisualIndex(data, g_SkillDatabase.HitVisual(skill)));
    }
}

// The visual a skill has in `visuals`, one of the lists by skill number; -1 for none.
int VisualOf(const std::vector<int>& visuals, int skill)
{
    return skill >= 0 && skill < static_cast<int>(visuals.size()) ? visuals[static_cast<size_t>(skill)] : -1;
}

double Lerp(const Data::Skills::VisualRange& range, double t)
{
    if (!range.middle)
    {
        return range.from + (range.to - range.from) * t;
    }
    constexpr double Half = 0.5;
    return t < Half ? range.from + (*range.middle - range.from) * (t / Half)
                    : *range.middle + (range.to - *range.middle) * ((t - Half) / Half);
}

// How opaque or bright the part is, `t` of the way through its life.
float Opacity(const VisualPart& part, double t)
{
    return static_cast<float>(Lerp(part.alpha, t) * PulseAt(part.pulses, t));
}

// The place of a bone of the character into `position`; false when the character isn't drawn yet or has no such bone.
bool BonePlace(CHARACTER* character, int bone, vec3_t position)
{
    if (bone < 0 || character == nullptr || character->Object.BoneTransform == nullptr)
    {
        return false;
    }
    BMD& model = Models[character->Object.Type];
    if (bone >= model.NumBones)
    {
        return false;
    }
    model.TransformByObjectBone(position, &character->Object, bone);
    return true;
}

// Takes the character's position into `position` while it is the one with `key`; else forgets the character.
void TrackCharacter(CHARACTER*& character, int key, vec3_t position)
{
    if (character == nullptr)
    {
        return;
    }
    if (!character->Object.Live || character->Key != key)
    {
        character = nullptr;
        return;
    }
    VectorCopy(character->Object.Position, position);
}

// Takes the place the part stands at now: its character's, or that of its bone.
void TrackAnchor(Instance& instance)
{
    TrackCharacter(instance.anchor, instance.anchorKey, instance.base);
    BonePlace(instance.anchor, instance.bone, instance.base);
}

// Takes the place the part goes to: its goal's, or that of the bone it ends at.
void TrackGoal(Instance& instance)
{
    TrackCharacter(instance.goal, instance.goalKey, instance.goalBase);
    BonePlace(instance.goal, instance.resolved->part->goalBone.value_or(-1), instance.goalBase);
}

// The way from `from` to `to`, as a character's facing; `fallback` when they are on the same spot.
float FacingTowards(const vec3_t from, const vec3_t to, float fallback)
{
    // Within a tile: an area skill can be aimed at the caster's own tile, whose centre a walking caster is off.
    constexpr float SameSpot = TERRAIN_SCALE * 0.6f;
    if (std::abs(to[0] - from[0]) < SameSpot && std::abs(to[1] - from[1]) < SameSpot)
    {
        return fallback;
    }
    const vec2_t goal{to[0], to[1]};
    return CreateAngle2D(from, goal);
}

// Whether the part is a ribbon over the whole way to the target.
bool IsRay(const VisualPart& part)
{
    return part.kind == VisualPartKind::Ribbon && part.tail <= 0.0;
}

// The anchor's position now, while the part follows it, and the goal's, which a part that travels, or a ray, always
// follows.
void AnchorPosition(Instance& instance)
{
    const VisualPart& part = *instance.resolved->part;
    if (part.follow)
    {
        TrackAnchor(instance);
    }
    if (part.travel || IsRay(part))
    {
        TrackGoal(instance);
        instance.facing = FacingTowards(instance.base, instance.goalBase, instance.facing);
    }
}

// Turns a way (right, forward, up) with `facing`; the characters face -y.
void TurnWay(const vec3_t way, float facing, vec3_t turned)
{
    const vec3_t local{-way[0], -way[1], way[2]};
    const vec3_t angle{0.f, 0.f, facing};
    float matrix[3][4];
    AngleMatrix(angle, matrix);
    VectorRotate(local, matrix, turned);
}

// Turns a way (right, forward, up) by `degrees` around the forward one.
void SwirlWay(double degrees, vec3_t way)
{
    constexpr double DegreesPerHalfTurn = 180.0;
    const double angle = degrees * Q_PI / DegreesPerHalfTurn;
    const double right = way[0];
    const double up = way[2];
    way[0] = static_cast<float>(right * std::cos(angle) - up * std::sin(angle));
    way[2] = static_cast<float>(right * std::sin(angle) + up * std::cos(angle));
}

// The part's offset and the way it has moved since, `age` seconds after its start, turned with the facing and by its
// swirl and orbit around its center.
void StartPosition(const Instance& instance, double age, vec3_t position)
{
    const VisualPart& part = *instance.resolved->part;
    const double moving = SecondsAtFirstSpeed(age, part.speedUp);
    const auto moved = [&part, moving](size_t axis)
    { return static_cast<float>(part.offset[axis] + part.velocity[axis] * moving); };
    vec3_t way{moved(0), moved(1), moved(2)};
    if (part.swirl != 0.0)
    {
        SwirlWay(part.swirl * age, way);
    }
    const vec3_t center{static_cast<float>(part.center[0]), static_cast<float>(part.center[1]),
                        static_cast<float>(part.center[2])};
    vec3_t turned;
    TurnWay(way, instance.facing + static_cast<float>(part.orbit * age), turned);
    VectorAdd(instance.base, turned, position);
    TurnWay(center, instance.facing, turned);
    VectorAdd(position, turned, position);
}

// Takes `position` from where the part starts to `way` (0 to 1) of its way to the goal, swung out by its bend.
void MoveAlongWay(const Instance& instance, float way, vec3_t position)
{
    const VisualPart& part = *instance.resolved->part;
    // A bone has a height of its own.
    const float height = static_cast<float>(part.goalHeight.value_or(part.goalBone ? 0.0 : part.offset[2]));
    const float swing = std::sin(way * Q_PI);
    const vec3_t bend{instance.bend[0] * swing, instance.bend[1] * swing, instance.bend[2] * swing};
    vec3_t turned;
    TurnWay(bend, instance.facing, turned);
    for (int axis = 0; axis < 3; ++axis)
    {
        const float end = instance.goalBase[axis] + (axis == 2 ? height : 0.f);
        position[axis] += (end - position[axis]) * way + turned[axis];
    }
}

// Where the part is `age` seconds after its start; `t` of the way through its life.
void PartPosition(const Instance& instance, double age, double t, vec3_t position)
{
    StartPosition(instance, age, position);
    if (!instance.resolved->part->travel)
    {
        return;
    }
    const double duration = (instance.end - instance.start) / MillisecondsPerSecond;
    const double way = instance.travelSpeedUp == 1.0 ? t
                                                     : SecondsAtFirstSpeed(age, instance.travelSpeedUp) /
                                                           SecondsAtFirstSpeed(duration, instance.travelSpeedUp);
    MoveAlongWay(instance, static_cast<float>(way), position);
}

// A number between -`most` and `most`.
float RandomWithin(double most)
{
    constexpr int Steps = 1000;
    return static_cast<float>(most * (2.0 * (Random::Rand() % (Steps + 1)) / Steps - 1.0));
}

// A bone of the part's character, taken at random, into `position`; false when the character is gone or not drawn yet.
bool RandomBone(const Instance& instance, vec3_t position)
{
    CHARACTER* character = instance.anchor;
    if (character == nullptr || !character->Object.Live || character->Key != instance.anchorKey ||
        character->Object.BoneTransform == nullptr)
    {
        return false;
    }
    BMD& model = Models[character->Object.Type];
    if (model.NumBones <= 0)
    {
        return false;
    }
    model.TransformByObjectBone(position, &character->Object, Random::Rand() % model.NumBones);
    return true;
}

// Makes the part's particles, trails or effects once, `age` seconds after its start and `t` of the way through its life.
void MakeOnce(const Instance& instance, double age, double t)
{
    const VisualPart& part = *instance.resolved->part;
    vec3_t place;
    PartPosition(instance, age, t, place);
    const float facing = instance.facing + static_cast<float>(part.orbit * age);
    const float scale = static_cast<float>(Lerp(part.scale, t));
    vec3_t light{static_cast<float>(part.color[0]), static_cast<float>(part.color[1]),
                 static_cast<float>(part.color[2])};
    for (int i = 0; i < part.count; ++i)
    {
        vec3_t start;
        if (!part.atBones || !RandomBone(instance, start))
        {
            VectorCopy(place, start);
        }
        vec3_t position;
        vec3_t angle;
        for (int axis = 0; axis < 3; ++axis)
        {
            position[axis] = start[axis] + RandomWithin(part.spread[axis]);
            angle[axis] = static_cast<float>(part.angle[axis]) + RandomWithin(part.angleSpread[axis]);
        }
        angle[2] += facing;
        if (part.kind == VisualPartKind::Trail)
        {
            CreateJoint(instance.resolved->type, position, position, angle, part.subType, nullptr, scale, -1, 0, 0, -1,
                        light);
        }
        else if (part.kind == VisualPartKind::Effect)
        {
            CreateEffect(instance.resolved->type, position, angle, light, part.subType);
        }
        else
        {
            CreateParticle(instance.resolved->type, position, angle, light, part.subType, scale);
        }
    }
}

// Makes the particles, trails or effects due by now; false once the part has made its last.
bool MakeDue(Instance& instance, double now)
{
    const VisualPart& part = *instance.resolved->part;
    if (part.rate <= 0.0)
    {
        // Once: a part that shows for a buff is asked again until its next time.
        if (instance.nextMake <= instance.start)
        {
            instance.nextMake = instance.start + 1.0;
            MakeOnce(instance, 0.0, 0.0);
        }
        return false;
    }
    const double wait = MillisecondsPerSecond / part.rate;
    while (instance.nextMake < now - LongestCatchUp)
    {
        instance.nextMake += wait;
    }
    for (; instance.nextMake <= now && instance.nextMake < instance.end; instance.nextMake += wait)
    {
        const double age = instance.nextMake - instance.start;
        MakeOnce(instance, age / MillisecondsPerSecond, age / (instance.end - instance.start));
    }
    return instance.nextMake < instance.end;
}

// Plays the part's sound at the character it stands at, or for everyone when that character is gone.
void PlaySoundPart(Instance& instance)
{
    CHARACTER* character = instance.anchor;
    if (character != nullptr && (!character->Object.Live || character->Key != instance.anchorKey))
    {
        character = nullptr;
    }
    std::optional<Audio::ScopedSoundPlace> place;
    if (character != nullptr)
    {
        Audio::PlaceCharacter(place, *character);
    }
    PlayBuffer(static_cast<ESound>(instance.resolved->type), character != nullptr ? &character->Object : nullptr);
}

// Moves the model off its place by the part's jitter, another way each game frame.
void JumpOffPlace(Instance& instance)
{
    if (WorldTime >= instance.nextMake)
    {
        instance.nextMake = WorldTime + MillisecondsPerSecond / AnimationFramesPerSecond;
        for (float& axis : instance.jump)
        {
            axis = RandomWithin(instance.resolved->part->jitter);
        }
        // Along the ground: rings and circles would sink into it.
        instance.jump[2] = 0.f;
    }
    VectorAdd(instance.object.Position, instance.jump, instance.object.Position);
}

// Turns the model so that its upright axis points from the bone it stands at to the part's other bone.
void PointToBone(Instance& instance)
{
    constexpr float DegreesPerHalfTurn = 180.f;
    vec3_t goal;
    if (!BonePlace(instance.anchor, instance.resolved->part->pointsTo.value_or(-1), goal))
    {
        return;
    }
    vec3_t way;
    VectorSubtract(goal, instance.base, way);
    const float level = std::hypot(way[0], way[1]);
    instance.object.Angle[0] = 0.f;
    instance.object.Angle[1] = std::atan2(level, way[2]) * DegreesPerHalfTurn / Q_PI;
    instance.object.Angle[2] = std::atan2(way[1], way[0]) * DegreesPerHalfTurn / Q_PI;
}

// The corner of the picture of the part's sheet that shows `age` seconds after its start, 0 to 1 along the texture.
std::array<float, 2> PictureCorner(const Data::Skills::VisualPictures& pictures, double age)
{
    const int picture = static_cast<int>(age * pictures.perSecond) % pictures.count;
    const float size = 1.f / static_cast<float>(pictures.side);
    return {static_cast<float>(picture % pictures.side) * size, static_cast<float>(picture / pictures.side) * size};
}

void MoveModel(Instance& instance, double age, double t, const vec3_t position)
{
    const VisualPart& part = *instance.resolved->part;
    OBJECT& o = instance.object;
    const float alpha = Opacity(part, t);
    // Drawn with its colors as they are, unlit, to add them to what is behind it or to take them from it.
    const bool blended = part.glow || part.subtract;
    o.Live = true;
    o.Type = instance.resolved->type;
    o.RenderType = part.subtract ? RENDER_DARK : 0;
    o.LightEnable = !blended;
    o.HiddenMesh = -1;
    o.BlendMesh = blended ? -2 : -1;
    o.BlendMeshLight = blended ? alpha : 1.f;
    o.Alpha = blended ? 1.f : alpha;
    o.AlphaEnable = !blended && alpha < 1.f;
    o.Scale = static_cast<float>(Lerp(part.scale, t));
    VectorCopy(position, o.Position);
    if (part.jitter > 0.0)
    {
        JumpOffPlace(instance);
    }
    for (int axis = 0; axis < 3; ++axis)
    {
        o.Angle[axis] = static_cast<float>(part.angle[axis] + part.spin[axis] * age);
        o.Light[axis] = static_cast<float>(part.color[axis]);
    }
    o.Angle[2] += instance.facing;
    if (part.pointsTo)
    {
        PointToBone(instance);
    }
    const BMD& model = Models[o.Type];
    const int keys = model.NumActions > 0 && model.Actions != nullptr ? model.Actions[0].NumAnimationKeys : 0;
    const std::array<float, 2> corner = PictureCorner(part.pictures, age);
    o.BlendMeshTexCoordU = corner[0] + static_cast<float>(std::fmod(part.scroll * age, 1.0));
    o.BlendMeshTexCoordV = corner[1];
    const double frame = keys > 1 ? std::fmod(age * AnimationFramesPerSecond * part.animationSpeed, keys - 1) : 0.0;
    o.CurrentAction = 0;
    o.AnimationFrame = static_cast<float>(frame);
    o.PriorAnimationFrame = o.AnimationFrame;
    o.Visible = TestFrustrum(o.Position, VisibleRange);
}

// Takes a sprite at the bones to another one each game frame; without a bone it stays at `position`.
void PlaceAtBone(Instance& instance, double now, vec3_t position)
{
    if (now >= instance.nextMake)
    {
        instance.nextMake = now + MillisecondsPerSecond / AnimationFramesPerSecond;
        instance.atBone = RandomBone(instance, instance.bonePlace);
    }
    if (instance.atBone)
    {
        VectorCopy(instance.bonePlace, position);
    }
}

// Puts a sprite on the weapon drawn again; false when that one doesn't show.
bool PlaceOnWeapon(const Instance& instance, double now, vec3_t position)
{
    // How long after it was last drawn a weapon still counts as showing, in milliseconds.
    constexpr double StillShows = 200.0;
    const auto found = s_drawnWeapons.find(instance.anchorKey);
    if (found == s_drawnWeapons.end() || now - found->second.time > StillShows)
    {
        return false;
    }
    const DrawnWeapon& weapon = found->second;
    const float along = static_cast<float>(instance.resolved->part->onWeapon.value_or(0.0));
    for (int axis = 0; axis < 3; ++axis)
    {
        position[axis] = weapon.grip[axis] + (weapon.tip[axis] - weapon.grip[axis]) * along;
    }
    return true;
}

// A sprite turns by its own angle; a ground part, like a model, on top of the way the parts face.
void MovePicture(Instance& instance, double age, double t, const vec3_t position)
{
    const VisualPart& part = *instance.resolved->part;
    const float alpha = Opacity(part, t);
    VectorCopy(position, instance.position);
    for (int axis = 0; axis < 3; ++axis)
    {
        instance.light[axis] = static_cast<float>(part.color[axis]) * alpha;
    }
    instance.scale = static_cast<float>(Lerp(part.scale, t));
    instance.rotation = static_cast<float>(part.angle[2] + part.spin[2] * age);
    if (part.kind == VisualPartKind::Ground)
    {
        instance.rotation += instance.facing;
    }
    instance.pictureReady = true;
}

// Whether the part makes something that then lives on its own.
bool MakesThings(VisualPartKind kind)
{
    return kind == VisualPartKind::Particle || kind == VisualPartKind::Trail || kind == VisualPartKind::Effect;
}

// Moves one part; false once it has ended.
bool MoveInstance(Instance& instance, double now)
{
    if (now < instance.start)
    {
        instance.object.Live = false;
        TrackAnchor(instance);
        return true;
    }
    const VisualPart& part = *instance.resolved->part;
    AnchorPosition(instance);
    if (MakesThings(part.kind))
    {
        return MakeDue(instance, now);
    }
    if (part.kind == VisualPartKind::Sound)
    {
        PlaySoundPart(instance);
        return false;
    }
    if (now >= instance.end)
    {
        return false;
    }
    const double age = (now - instance.start) / MillisecondsPerSecond;
    const double t = std::clamp((now - instance.start) / (instance.end - instance.start), 0.0, 1.0);
    vec3_t position;
    PartPosition(instance, age, t, position);
    if (part.atBones)
    {
        PlaceAtBone(instance, now, position);
    }
    if (part.onWeapon && !PlaceOnWeapon(instance, now, position))
    {
        instance.pictureReady = false;
        return true;
    }
    if (part.kind == VisualPartKind::Model)
    {
        MoveModel(instance, age, t, position);
    }
    else
    {
        MovePicture(instance, age, t, position);
    }
    return true;
}

Instance* FreeInstance()
{
    const auto free = std::ranges::find(s_instances, false, &Instance::live);
    return free != s_instances.end() ? &*free : nullptr;
}

// What a visual plays for. `previous`: the target hit before, or nullptr; `target` and `targetPoint` as Play has them;
// `order`: the target's number among those hit.
struct Scene
{
    int skill = -1;
    CHARACTER* caster = nullptr;
    CHARACTER* previous = nullptr;
    CHARACTER* target = nullptr;
    const float* targetPoint = nullptr;
    int order = 0;
    // The visual with a buff or a monster that plays, or -1.
    int lastingVisual = -1;
    // Picks the bone of the parts at a random one.
    int anyBone = Random::Rand();
};

// The part that shows of the caster's last cast of the skill and is marked as its source; nullptr for none.
const Instance* FindSource(const Scene& scene)
{
    const Instance* source = nullptr;
    for (const Instance& instance : s_instances)
    {
        const bool matches = instance.live && instance.resolved->part->source && instance.skill == scene.skill &&
                             instance.casterKey == scene.caster->Key && WorldTime >= instance.start;
        if (matches && (source == nullptr || instance.start > source->start))
        {
            source = &instance;
        }
    }
    return source;
}

// Puts the part at `source`, in its place now.
void StandAtSource(const Instance& source, Instance& instance)
{
    const double age = WorldTime - source.start;
    instance.anchor = nullptr;
    PartPosition(source, age / MillisecondsPerSecond, std::clamp(age / (source.end - source.start), 0.0, 1.0),
                 instance.base);
}

// The bone of the anchor the part stands at, -1 for none.
int PickBone(const VisualPart& part, const Scene& scene, const CHARACTER& anchor)
{
    if (part.bone != Data::Skills::AnyBone)
    {
        return part.bone.value_or(-1);
    }
    const int bones = Models[anchor.Object.Type].NumBones;
    return bones > 0 ? scene.anyBone % bones : -1;
}

// The character and point a part stands at, and the ones it travels to: the target, else the point aimed at, else the
// caster.
void PickAnchor(const VisualPart& part, const Scene& scene, Instance& instance)
{
    CHARACTER* caster = scene.caster;
    CHARACTER* target = scene.target;
    const float* targetPoint = scene.targetPoint;
    CHARACTER* goal = part.toCaster ? caster : target;
    instance.goal = goal;
    instance.goalKey = goal != nullptr ? goal->Key : 0;
    if (goal != nullptr)
    {
        VectorCopy(goal->Object.Position, instance.goalBase);
    }
    else if (targetPoint != nullptr)
    {
        VectorCopy(targetPoint, instance.goalBase);
    }
    else
    {
        VectorCopy(caster->Object.Position, instance.goalBase);
    }

    CHARACTER* anchor = caster;
    if (part.anchor == VisualAnchor::Target && target != nullptr)
    {
        anchor = target;
    }
    else if (part.anchor == VisualAnchor::Previous && scene.previous != nullptr)
    {
        anchor = scene.previous;
    }
    instance.anchor = anchor;
    instance.anchorKey = anchor->Key;
    instance.bone = PickBone(part, scene, *anchor);
    VectorCopy(anchor->Object.Position, instance.base);
    BonePlace(anchor, instance.bone, instance.base);
    BonePlace(goal, part.goalBone.value_or(-1), instance.goalBase);
    if (part.anchor == VisualAnchor::Target && target == nullptr && targetPoint != nullptr)
    {
        instance.anchor = nullptr;
        VectorCopy(targetPoint, instance.base);
    }
}

// The way the parts face: from the caster to the target, or to the point aimed at, when there is one; else the way the
// caster faces.
float SceneFacing(const Scene& scene)
{
    const OBJECT& caster = scene.caster->Object;
    if (scene.target != nullptr && scene.target != scene.caster)
    {
        return FacingTowards(caster.Position, scene.target->Object.Position, caster.Angle[2]);
    }
    if (scene.targetPoint != nullptr)
    {
        return FacingTowards(caster.Position, scene.targetPoint, caster.Angle[2]);
    }
    return caster.Angle[2];
}

// What the visual's delays are divided by at the hero's attack speed, which every character's animations play at.
double DelayDivisor(int visual)
{
    const double attackSpeed = CharacterAttribute != nullptr ? CharacterAttribute->AttackSpeed : 0.0;
    return 1.0 + attackSpeed * s_timings[static_cast<size_t>(visual)].attackSpeedUp;
}

// How many seconds a part that travels at the visual's speed takes from the caster to the target or the point aimed at;
// 0 for a visual without a speed.
double FlightSeconds(const VisualTiming& timing, const Scene& scene)
{
    if (timing.speed <= 0.0)
    {
        return 0.0;
    }
    const float* goal = scene.target != nullptr ? scene.target->Object.Position : scene.targetPoint;
    if (goal == nullptr)
    {
        return ShortestFlight;
    }
    const vec3_t& from = scene.caster->Object.Position;
    const double distance = std::hypot(goal[0] - from[0], goal[1] - from[1]);
    return std::max(SecondsToCover(distance, timing.speed, timing.speedUp, LongestFlight), ShortestFlight);
}

// When the part starts and ends, and how it goes to its goal. `flight`: FlightSeconds; `delay`: how many seconds after
// now it starts.
void TimeInstance(const VisualTiming& timing, double flight, double delay, Instance& instance)
{
    const VisualPart& part = *instance.resolved->part;
    const bool atVisualSpeed = part.travel && timing.speed > 0.0;
    instance.start = WorldTime + (delay + (part.onArrival ? flight : 0.0)) * MillisecondsPerSecond;
    instance.end = instance.start + (atVisualSpeed ? flight : part.duration) * MillisecondsPerSecond;
    instance.nextMake = instance.start;
    instance.travelSpeedUp = atVisualSpeed ? timing.speedUp : 1.0;
    for (int axis = 0; axis < 3; ++axis)
    {
        instance.bend[axis] = RandomWithin(part.bend[axis]);
    }
}

// Starts the visual's parts, `delay` seconds later than their own delays say.
void StartVisual(int visual, const Scene& scene, double delay)
{
    const VisualTiming& timing = s_timings[static_cast<size_t>(visual)];
    const float facing = SceneFacing(scene);
    const double divisor = DelayDivisor(visual);
    const double flight = FlightSeconds(timing, scene);
    const Instance* source = FindSource(scene);
    for (const ResolvedPart& resolved : s_visuals[static_cast<size_t>(visual)])
    {
        const VisualPart& part = *resolved.part;
        const bool left = (part.firstOnly && scene.order > 0) || (part.anchor == VisualAnchor::Source && source == nullptr);
        Instance* instance = resolved.type >= 0 && !left ? FreeInstance() : nullptr;
        if (instance == nullptr)
        {
            continue;
        }
        instance->live = true;
        instance->resolved = &resolved;
        instance->facing = facing;
        instance->casterKey = scene.caster->Key;
        instance->skill = scene.skill;
        instance->lastingVisual = scene.lastingVisual;
        TimeInstance(timing, flight, delay + part.delay / divisor, *instance);
        instance->object.Live = false;
        instance->pictureReady = false;
        instance->atBone = false;
        PickAnchor(part, scene, *instance);
        if (part.anchor == VisualAnchor::Source)
        {
            StandAtSource(*source, *instance);
        }
    }
}

// Whether the character has the buff of the visual, or is its monster, and is alive to show it.
bool ShowsLastingVisual(const CHARACTER& character, int visual)
{
    const OBJECT& o = character.Object;
    if (!o.Live || character.Dead != 0)
    {
        return false;
    }
    const VisualTiming& timing = s_timings[static_cast<size_t>(visual)];
    if (timing.whileMonster != 0)
    {
        // Not by its kind: a summoned monster has a player's.
        return static_cast<int>(character.MonsterIndex) == timing.whileMonster;
    }
    return o.m_BuffMap.isBuff(static_cast<eBuffState>(timing.whileBuff));
}

// Whether the part may go on: one that shows for a buff or on a monster ends with it.
bool MayStillShow(const Instance& instance)
{
    return instance.lastingVisual < 0 || (instance.anchor != nullptr && instance.anchor->Key == instance.anchorKey &&
                                          ShowsLastingVisual(*instance.anchor, instance.lastingVisual));
}

// Moves the part, and starts it again at its end when it shows for a buff or on a monster; false once it has ended.
bool MoveOrRepeat(Instance& instance, double now)
{
    if (MoveInstance(instance, now))
    {
        return true;
    }
    if (instance.lastingVisual < 0)
    {
        return false;
    }
    if (now >= instance.end)
    {
        const double life = instance.end - instance.start;
        // From the end of the time before, so nothing blinks; from now after a longer stop.
        instance.start = now - instance.end < life ? instance.end : now;
        instance.end = instance.start + life;
        instance.nextMake = instance.start;
        return MoveInstance(instance, now) || MakesThings(instance.resolved->part->kind);
    }
    // Its particles are made; it waits for the next time.
    return true;
}

// Starts the visuals of the buffs and monsters on the characters that have or are one and don't show it yet.
void StartLastingVisuals()
{
    for (const int visual : s_lastingVisuals)
    {
        for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
        {
            CHARACTER& character = CharactersClient[i];
            if (!ShowsLastingVisual(character, visual))
            {
                continue;
            }
            const auto plays = [&character, visual](const Instance& instance)
            {
                return instance.live && instance.lastingVisual == visual && instance.anchor == &character &&
                       instance.anchorKey == character.Key;
            };
            if (std::ranges::none_of(s_instances, plays))
            {
                StartVisual(visual, {.caster = &character, .target = &character, .lastingVisual = visual}, 0.0);
            }
        }
    }
}

// The points of a ribbon now: over the whole way to the goal for a ray, else over the way it came in its last `tail`
// seconds, `shown` of them.
void RibbonPoints(const Instance& instance, double age, double shown, std::array<RibbonPoint, RibbonPointCount>& points)
{
    const VisualPart& part = *instance.resolved->part;
    const double duration = (instance.end - instance.start) / MillisecondsPerSecond;
    for (size_t i = 0; i < RibbonPointCount; ++i)
    {
        const double way = static_cast<double>(i) / static_cast<double>(RibbonPieces);
        vec3_t position;
        if (IsRay(part))
        {
            StartPosition(instance, age, position);
            MoveAlongWay(instance, static_cast<float>(way), position);
        }
        else
        {
            const double then = age - shown * (1.0 - way);
            PartPosition(instance, then, then / duration, position);
        }
        points[i] = {position[0], position[1], position[2]};
    }
}

// How a ribbon or a ground part mixes with what is behind it.
Render::EffectDrawing::Blend BlendOf(const VisualPart& part)
{
    return part.subtract ? Render::EffectDrawing::Blend::Subtract : Render::EffectDrawing::Blend::Glow;
}

// Draws the part's texture along its way, `scale` units wide.
void RenderRibbon(const Instance& instance)
{
    using namespace Render::EffectDrawing;
    const VisualPart& part = *instance.resolved->part;
    const double age = (WorldTime - instance.start) / MillisecondsPerSecond;
    const double shown = std::min(part.tail, age);
    std::array<RibbonPoint, RibbonPointCount> points;
    RibbonPoints(instance, age, shown, points);
    if (part.jitter > 0.0)
    {
        // Another way each game frame, and another for each part.
        const auto frame = static_cast<std::uint32_t>(WorldTime * AnimationFramesPerSecond / MillisecondsPerSecond);
        const auto number = static_cast<std::uint32_t>(&instance - s_instances.data());
        JitterRibbon(points, static_cast<float>(part.jitter), 1 + frame * static_cast<std::uint32_t>(MaxInstances) + number);
    }
    const double scrolled = std::fmod(part.scroll * age, 1.0);
    const double length = IsRay(part) ? part.repeat : part.repeat * shown / part.tail;
    // With a repeat below 0 the texture starts at the front of the ribbon, else at its end.
    const RibbonLook look{.width = instance.scale,
                          .textureFrom = static_cast<float>(scrolled - std::min(length, 0.0)),
                          .textureTo = static_cast<float>(scrolled + std::max(length, 0.0)),
                          .color = mu::PackABGR(instance.light[0], instance.light[1], instance.light[2], 1.f)};
    std::array<mu::Vertex3D, RibbonVertexCount> vertices;
    EffectDrawer& out = ActiveEffectDrawer();
    out.SetState({.blend = BlendOf(part)});
    const auto draw = [&out, &vertices, &instance]
    { out.DrawQuads({vertices, static_cast<std::uint32_t>(instance.resolved->type)}); };
    if (part.cross)
    {
        BuildFixedRibbon(points, look, LevelSide(points), vertices);
        draw();
        BuildFixedRibbon(points, look, {0.f, 0.f, 1.f}, vertices);
        draw();
    }
    else
    {
        BuildRibbon(points, look, {g_Camera.Position[0], g_Camera.Position[1], g_Camera.Position[2]}, vertices);
        draw();
    }
    out.SetState({.blend = Blend::Off});
}

// Draws a model that glows or subtracts with a color of its own for each mesh.
void RenderMeshColors(const Instance& instance)
{
    const std::vector<std::array<double, 3>>& colors = instance.resolved->part->meshColors;
    const OBJECT& o = instance.object;
    if (!Calc_RenderObject(&o, false, 0))
    {
        return;
    }
    const int flags = RENDER_TEXTURE | (o.RenderType == RENDER_DARK ? RENDER_DARK : 0);
    BMD& model = Models[o.Type];
    model.BeginRender(o.Alpha);
    for (int mesh = 0; mesh < model.NumMeshs; ++mesh)
    {
        const std::array<double, 3>& color = colors[std::min(static_cast<size_t>(mesh), colors.size() - 1)];
        Vector(static_cast<float>(color[0]), static_cast<float>(color[1]), static_cast<float>(color[2]),
               model.BodyLight);
        model.RenderMesh(mesh, flags, o.Alpha, mesh, o.BlendMeshLight, o.BlendMeshTexCoordU,
                         o.BlendMeshTexCoordV);
    }
    model.EndRender();
}

void RenderModel(const Instance& instance)
{
    if (instance.resolved->part->meshColors.empty())
    {
        RenderObject(&instance.object);
    }
    else
    {
        RenderMeshColors(instance);
    }
}

// Draws the part's texture flat on the ground, `scale` tiles wide, as far above it as the part's offset says.
void RenderGround(const Instance& instance)
{
    using namespace Render::EffectDrawing;
    // Above the ground's own faces, or they would show through.
    constexpr float AboveGround = 5.f;
    if (instance.scale <= 0.f || !TestFrustrum(instance.position, VisibleRange + instance.scale * TERRAIN_SCALE * 0.5f))
    {
        return;
    }
    const float height = AboveGround + static_cast<float>(instance.resolved->part->offset[2]);
    EffectDrawer& out = ActiveEffectDrawer();
    out.SetState({.blend = BlendOf(*instance.resolved->part)});
    out.DrawDecal(Decal(instance.resolved->type, instance.position[0], instance.position[1], instance.scale,
                        instance.scale, instance.light, instance.rotation, 1.f, height));
    out.SetState({.blend = Blend::Off});
}

// Notes where the weapon's grip and tip are, for a model that names those bones.
void NoteDrawnWeapon(int characterKey, BMD& model, vec34_t* bones)
{
    const int grip = model.FindBone("grip");
    const int tip = model.FindBone("tip");
    if (bones == nullptr || grip < 0 || tip < 0)
    {
        return;
    }
    DrawnWeapon& drawn = s_drawnWeapons[characterKey];
    drawn.time = WorldTime;
    vec3_t boneOrigin{};
    model.TransformPosition(bones[grip], boneOrigin, drawn.grip, true);
    model.TransformPosition(bones[tip], boneOrigin, drawn.tip, true);
}

// Draws the weapon in the right hand of the part's character again, at the part's bone and under its texture.
void RenderWeapon(const Instance& instance)
{
    const CHARACTER* character = instance.anchor;
    if (character == nullptr || character->Weapon[0].Type < 0 || !character->Object.Visible)
    {
        return;
    }
    const VisualPart& part = *instance.resolved->part;
    const double run = part.scroll * (WorldTime - instance.start) / MillisecondsPerSecond;
    LinkedPartCover cover{.texture = instance.resolved->type,
                          .u = static_cast<float>(std::fmod(run, 1.0)),
                          // Upwards at half the speed, as in the original client.
                          .v = static_cast<float>(std::fmod(run * 0.5, 1.0))};
    VectorCopy(instance.light, cover.color);
    const LinkedPartLook look{character->Object.Scale, character->Light, &cover};
    const PART_t& weapon = character->Weapon[0];
    vec34_t* bones = RenderLinkObject(0.f, 0.f, 0.f, character, &weapon, weapon.Type, 0, 0, false, true, 0, true,
                                      part.bone.value_or(weapon.LinkBone), &look);
    NoteDrawnWeapon(character->Key, Models[weapon.Type], bones);
}

// Draws one picture of the part's sheet, as large as the whole sheet would be.
void RenderPicture(const Instance& instance)
{
    using namespace Render::EffectDrawing;
    const Data::Skills::VisualPictures& pictures = instance.resolved->part->pictures;
    const std::array<float, 2> corner =
        PictureCorner(pictures, (WorldTime - instance.start) / MillisecondsPerSecond);
    const BITMAP_t* bitmap = Bitmaps.GetTexture(instance.resolved->type);
    SpriteDraw draw;
    draw.texture = instance.resolved->type;
    VectorCopy(instance.position, draw.position);
    VectorCopy(instance.light, draw.light);
    draw.width = bitmap->Width * instance.scale;
    draw.height = bitmap->Height * instance.scale;
    draw.rotation = instance.rotation;
    draw.u = corner[0];
    draw.v = corner[1];
    draw.uWidth = 1.f / static_cast<float>(pictures.side);
    draw.vHeight = draw.uWidth;
    draw.state.blend = BlendOf(*instance.resolved->part);
    ActiveEffectDrawer().DrawSprite(draw);
}

void RenderSpritePart(const Instance& instance)
{
    const VisualPart& part = *instance.resolved->part;
    if (part.pictures.count > 1)
    {
        RenderPicture(instance);
        return;
    }
    vec3_t position;
    vec3_t light;
    VectorCopy(instance.position, position);
    VectorCopy(instance.light, light);
    // A sprite's SubType picks how it is drawn (DescribeSprite).
    constexpr int GlowingSprite = 0;
    constexpr int DarkeningSprite = 1;
    CreateSprite(instance.resolved->type, position, instance.scale, light, nullptr, instance.rotation,
                 part.subtract ? DarkeningSprite : GlowingSprite);
}
} // namespace

void LoadAssets()
{
    const Data::Skills::SkillVisualsData& data = g_SkillVisualDatabase.Get();
    const std::vector<int> modelSlots = LoadModels(data.models);
    const std::vector<int> textureIndices = LoadTextures(data);
    s_visuals.clear();
    s_timings.clear();
    s_lastingVisuals.clear();
    for (const SkillVisual& visual : data.visuals)
    {
        s_timings.push_back({visual.hitDelay, visual.attackSpeedUp, visual.speed, visual.speedUp, visual.whileBuff,
                             visual.whileMonster});
        if (visual.whileBuff != 0 || visual.whileMonster != 0)
        {
            s_lastingVisuals.push_back(static_cast<int>(s_timings.size()) - 1);
        }
        std::vector<ResolvedPart>& parts = s_visuals.emplace_back();
        for (const VisualPart& part : visual.parts)
        {
            parts.push_back({&part, ResolveType(part, data, modelSlots, textureIndices)});
        }
    }
    ResolveSkills(data);
}

void Play(int skill, CHARACTER* caster, CHARACTER* target, const float* targetPoint)
{
    const int visual = VisualOf(s_castVisuals, skill);
    if (caster != nullptr && visual >= 0)
    {
        StartVisual(visual, {.skill = skill, .caster = caster, .target = target, .targetPoint = targetPoint}, 0.0);
    }
}

bool HasHitVisual(int skill)
{
    return VisualOf(s_hitVisuals, skill) >= 0;
}

void PlayHit(int skill, CHARACTER* caster, CHARACTER* previous, CHARACTER* target, int order)
{
    const int visual = VisualOf(s_hitVisuals, skill);
    if (caster != nullptr && target != nullptr && visual >= 0)
    {
        StartVisual(visual, {.skill = skill, .caster = caster, .previous = previous, .target = target, .order = order},
                    s_timings[static_cast<size_t>(visual)].hitDelay * order);
    }
}

void Move()
{
    const double now = WorldTime;
    StartLastingVisuals();
    for (Instance& instance : s_instances)
    {
        if (instance.live && !(MayStillShow(instance) && MoveOrRepeat(instance, now)))
        {
            instance.live = false;
            instance.object.Live = false;
        }
    }
}

void Render()
{
    for (const Instance& instance : s_instances)
    {
        if (!instance.live || WorldTime < instance.start)
        {
            continue;
        }
        const VisualPartKind kind = instance.resolved->part->kind;
        if (kind == VisualPartKind::Model && instance.object.Live && instance.object.Visible)
        {
            RenderModel(instance);
        }
        else if (kind == VisualPartKind::Ribbon && instance.pictureReady)
        {
            RenderRibbon(instance);
        }
        else if (kind == VisualPartKind::Ground && instance.pictureReady)
        {
            RenderGround(instance);
        }
        else if (kind == VisualPartKind::Weapon && instance.pictureReady)
        {
            RenderWeapon(instance);
        }
        else if (kind == VisualPartKind::Sprite && instance.pictureReady)
        {
            RenderSpritePart(instance);
        }
    }
}

void Clear()
{
    s_drawnWeapons.clear();
    for (Instance& instance : s_instances)
    {
        instance.live = false;
        instance.object.Live = false;
    }
}
} // namespace Render::SkillVisuals
