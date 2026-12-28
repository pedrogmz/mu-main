#include "stdafx.h"

#include "SkillVisuals.h"

#include "Audio/DSPlaySound.h"
#include "Audio/SoundIds.h"
#include "Audio/SoundPlaces.h"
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
#include "Render/Sprites/GlobalBitmap.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Render/Textures/ZzzOpenglUtil.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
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
constexpr size_t MaxInstances = 384;
constexpr double MillisecondsPerSecond = 1000.0;
// The game frames per second the models' animation speeds count in.
constexpr double AnimationFramesPerSecond = 25.0;
// The radius the frustum test gives a part, as the effects have.
constexpr float VisibleRange = 400.f;
constexpr float TileCenter = 0.5f;
// How many milliseconds late a part still makes particles or trails; after a longer stop, such as a tab in the
// background, it leaves out what it missed.
constexpr double LongestCatchUp = 200.0;
// What the loader names a missing texture.
constexpr GLuint NoTexture = BITMAP_UNKNOWN;

// A part with what it draws found: a model slot, a texture or sprite type, a particle or joint type, or a sound.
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
    vec3_t base{};
    // Where a part that travels goes: the target character while it is the same one, else the point it was at.
    CHARACTER* goal = nullptr;
    int goalKey = 0;
    vec3_t goalBase{};
    float facing = 0.f;
    double start = 0.0;
    double end = 0.0;
    // When a part with a rate makes its next particles or trails, or a sprite at the bones goes to another.
    double nextMake = 0.0;
    // The bone's place a sprite at the bones shows at, once it has found one.
    bool atBone = false;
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
// By visual: its hitDelay, in seconds.
std::vector<double> s_hitDelays;
// By visual: its attackSpeedUp.
std::vector<double> s_attackSpeedUps;
// By skill number: the visual its cast shows, and the one each target it hit shows, or -1.
std::vector<int> s_castVisuals;
std::vector<int> s_hitVisuals;
std::array<Instance, MaxInstances> s_instances;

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

std::vector<int> LoadTextures(const std::vector<VisualAsset>& textures)
{
    std::vector<int> indices;
    for (const VisualAsset& texture : textures)
    {
        const GLuint index = Bitmaps.LoadImage(Data::Paths::ToLoaderPath("Data/" + texture.file), GL_LINEAR,
                                               GL_CLAMP_TO_EDGE);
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

// The number a part draws: its model slot, texture or sprite type, particle type, joint type or sound; -1 when it has
// none.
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

// The anchor's position now, while the part follows it, and the goal's, which a part that travels always follows.
void AnchorPosition(Instance& instance)
{
    const VisualPart& part = *instance.resolved->part;
    if (part.follow)
    {
        TrackCharacter(instance.anchor, instance.anchorKey, instance.base);
    }
    if (part.travel)
    {
        TrackCharacter(instance.goal, instance.goalKey, instance.goalBase);
        instance.facing = FacingTowards(instance.base, instance.goalBase, instance.facing);
    }
}

// The part's offset (right, forward, up) and the way it has moved since, `age` seconds after its start, turned with the
// facing and by its orbit; the characters face -y. A part that travels is `t` of the way to the goal, at the same
// height above it.
void PartPosition(const Instance& instance, double age, double t, vec3_t position)
{
    const VisualPart& part = *instance.resolved->part;
    const auto moved = [&part, age](size_t axis)
    { return static_cast<float>(part.offset[axis] + part.velocity[axis] * age); };
    const vec3_t local{-moved(0), -moved(1), moved(2)};
    const vec3_t facing{0.f, 0.f, instance.facing + static_cast<float>(part.orbit * age)};
    float matrix[3][4];
    AngleMatrix(facing, matrix);
    vec3_t turned;
    VectorRotate(local, matrix, turned);
    VectorAdd(instance.base, turned, position);
    if (!part.travel)
    {
        return;
    }
    const float way = static_cast<float>(t);
    for (int axis = 0; axis < 3; ++axis)
    {
        const float end = instance.goalBase[axis] + (axis == 2 ? local[2] : 0.f);
        position[axis] += (end - position[axis]) * way;
    }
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

// Makes the part's particles or trails once, `age` seconds after its start and `t` of the way through its life.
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
        else
        {
            CreateParticle(instance.resolved->type, position, angle, light, part.subType, scale);
        }
    }
}

// Makes the particles or trails due by now; false once the part has made its last.
bool MakeDue(Instance& instance, double now)
{
    const VisualPart& part = *instance.resolved->part;
    if (part.rate <= 0.0)
    {
        MakeOnce(instance, 0.0, 0.0);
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

void MoveModel(Instance& instance, double age, double t, const vec3_t position)
{
    const VisualPart& part = *instance.resolved->part;
    OBJECT& o = instance.object;
    const float alpha = static_cast<float>(Lerp(part.alpha, t));
    o.Live = true;
    o.Type = instance.resolved->type;
    o.LightEnable = !part.glow;
    o.HiddenMesh = -1;
    o.BlendMesh = part.glow ? -2 : -1;
    o.BlendMeshLight = part.glow ? alpha : 1.f;
    o.Alpha = part.glow ? 1.f : alpha;
    o.AlphaEnable = !part.glow && alpha < 1.f;
    o.Scale = static_cast<float>(Lerp(part.scale, t));
    VectorCopy(position, o.Position);
    for (int axis = 0; axis < 3; ++axis)
    {
        o.Angle[axis] = static_cast<float>(part.angle[axis] + part.spin[axis] * age);
        o.Light[axis] = static_cast<float>(part.color[axis]);
    }
    o.Angle[2] += instance.facing;
    const BMD& model = Models[o.Type];
    const int keys = model.NumActions > 0 && model.Actions != nullptr ? model.Actions[0].NumAnimationKeys : 0;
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

// A sprite turns by its own angle; a ground part, like a model, on top of the way the parts face.
void MovePicture(Instance& instance, double age, double t, const vec3_t position)
{
    const VisualPart& part = *instance.resolved->part;
    const float alpha = static_cast<float>(Lerp(part.alpha, t));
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

// Moves one part; false once it has ended.
bool MoveInstance(Instance& instance, double now)
{
    if (now < instance.start)
    {
        instance.object.Live = false;
        TrackCharacter(instance.anchor, instance.anchorKey, instance.base);
        return true;
    }
    const VisualPart& part = *instance.resolved->part;
    AnchorPosition(instance);
    if (part.kind == VisualPartKind::Particle || part.kind == VisualPartKind::Trail)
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

// Who a visual plays for. `previous`: the target hit before, or nullptr; `target` and `targetPoint` as Play has them.
struct Scene
{
    CHARACTER* caster = nullptr;
    CHARACTER* previous = nullptr;
    CHARACTER* target = nullptr;
    const float* targetPoint = nullptr;
};

// The character and point a part stands at, and the ones it travels to: the target, else the point aimed at, else the
// caster.
void PickAnchor(const VisualPart& part, const Scene& scene, Instance& instance)
{
    CHARACTER* caster = scene.caster;
    CHARACTER* target = scene.target;
    const float* targetPoint = scene.targetPoint;
    instance.goal = target;
    instance.goalKey = target != nullptr ? target->Key : 0;
    if (target != nullptr)
    {
        VectorCopy(target->Object.Position, instance.goalBase);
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
    VectorCopy(anchor->Object.Position, instance.base);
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
    return 1.0 + attackSpeed * s_attackSpeedUps[static_cast<size_t>(visual)];
}

// Starts the visual's parts, `delay` seconds later than their own delays say.
void StartVisual(int visual, const Scene& scene, double delay)
{
    const double now = WorldTime;
    const float facing = SceneFacing(scene);
    const double divisor = DelayDivisor(visual);
    for (const ResolvedPart& resolved : s_visuals[static_cast<size_t>(visual)])
    {
        Instance* instance = resolved.type >= 0 ? FreeInstance() : nullptr;
        if (instance == nullptr)
        {
            continue;
        }
        const VisualPart& part = *resolved.part;
        instance->live = true;
        instance->resolved = &resolved;
        instance->facing = facing;
        instance->start = now + (delay + part.delay / divisor) * MillisecondsPerSecond;
        instance->end = instance->start + part.duration * MillisecondsPerSecond;
        instance->nextMake = instance->start;
        instance->object.Live = false;
        instance->pictureReady = false;
        instance->atBone = false;
        PickAnchor(part, scene, *instance);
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
    out.SetState({.blend = Blend::Glow});
    out.DrawDecal(Decal(instance.resolved->type, instance.position[0], instance.position[1], instance.scale,
                        instance.scale, instance.light, instance.rotation, 1.f, height));
    out.SetState({.blend = Blend::Off});
}
} // namespace

void LoadAssets()
{
    const Data::Skills::SkillVisualsData& data = g_SkillVisualDatabase.Get();
    const std::vector<int> modelSlots = LoadModels(data.models);
    const std::vector<int> textureIndices = LoadTextures(data.textures);
    s_visuals.clear();
    s_hitDelays.clear();
    s_attackSpeedUps.clear();
    for (const SkillVisual& visual : data.visuals)
    {
        s_hitDelays.push_back(visual.hitDelay);
        s_attackSpeedUps.push_back(visual.attackSpeedUp);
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
        StartVisual(visual, {.caster = caster, .target = target, .targetPoint = targetPoint}, 0.0);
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
        StartVisual(visual, {.caster = caster, .previous = previous, .target = target},
                    s_hitDelays[static_cast<size_t>(visual)] * order);
    }
}

void Move()
{
    const double now = WorldTime;
    for (Instance& instance : s_instances)
    {
        if (instance.live && !MoveInstance(instance, now))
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
            RenderObject(&instance.object);
        }
        else if (kind == VisualPartKind::Ground && instance.pictureReady)
        {
            RenderGround(instance);
        }
        else if (kind == VisualPartKind::Sprite && instance.pictureReady)
        {
            vec3_t position;
            vec3_t light;
            VectorCopy(instance.position, position);
            VectorCopy(instance.light, light);
            CreateSprite(instance.resolved->type, position, instance.scale, light, nullptr, instance.rotation);
        }
    }
}

void Clear()
{
    for (Instance& instance : s_instances)
    {
        instance.live = false;
        instance.object.Live = false;
    }
}
} // namespace Render::SkillVisuals
