#include "stdafx.h"

#include "SkillVisualsJson.h"

#include "Audio/SoundIds.h"
#include "Data/GameData/ItemData/ItemJsonCommon.h"
#include "Data/GameData/ItemData/ItemModelJsonValues.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <optional>
#include <set>

namespace Data::Skills
{
namespace
{
using Items::ItemDataIssue;
using Items::ItemDataIssueSeverity;
using Items::Json::OrderedJson;

namespace Keys
{
constexpr const char* Models = "models";
constexpr const char* Textures = "textures";
constexpr const char* Visuals = "visuals";
constexpr const char* Name = "name";
constexpr const char* File = "file";
constexpr const char* HitDelay = "hitDelay";
constexpr const char* AttackSpeedUp = "attackSpeedUp";
constexpr const char* Speed = "speed";
constexpr const char* SpeedUp = "speedUp";
constexpr const char* Parts = "parts";
constexpr const char* Model = "model";
constexpr const char* Sprite = "sprite";
constexpr const char* Particle = "particle";
constexpr const char* Trail = "trail";
constexpr const char* Ground = "ground";
constexpr const char* Ribbon = "ribbon";
constexpr const char* Weapon = "weapon";
constexpr const char* Effect = "effect";
constexpr const char* Sound = "sound";
constexpr const char* WhileBuff = "whileBuff";
constexpr const char* WhileMonster = "whileMonster";
constexpr const char* At = "at";
constexpr const char* Bone = "bone";
constexpr const char* PointsTo = "pointsTo";
constexpr const char* OnWeapon = "onWeapon";
constexpr const char* Follow = "follow";
constexpr const char* Travel = "travel";
constexpr const char* ToCaster = "toCaster";
constexpr const char* GoalHeight = "goalHeight";
constexpr const char* GoalBone = "goalBone";
constexpr const char* Bend = "bend";
constexpr const char* OnArrival = "onArrival";
constexpr const char* FirstOnly = "firstOnly";
constexpr const char* Source = "source";
constexpr const char* Delay = "delay";
constexpr const char* Duration = "duration";
constexpr const char* Offset = "offset";
constexpr const char* Velocity = "velocity";
constexpr const char* Angle = "angle";
constexpr const char* Spin = "spin";
constexpr const char* Orbit = "orbit";
constexpr const char* Swirl = "swirl";
constexpr const char* Center = "center";
constexpr const char* Scale = "scale";
constexpr const char* Alpha = "alpha";
constexpr const char* Pulses = "pulses";
constexpr const char* Color = "color";
constexpr const char* Glow = "glow";
constexpr const char* Subtract = "subtract";
constexpr const char* MeshColors = "meshColors";
constexpr const char* Scroll = "scroll";
constexpr const char* Tail = "tail";
constexpr const char* Repeat = "repeat";
constexpr const char* Cross = "cross";
constexpr const char* Jitter = "jitter";
constexpr const char* Pictures = "pictures";
constexpr const char* AnimationSpeed = "animationSpeed";
constexpr const char* Count = "count";
constexpr const char* SubType = "subType";
constexpr const char* Rate = "rate";
constexpr const char* Spread = "spread";
constexpr const char* AngleSpread = "angleSpread";
constexpr const char* AtBones = "atBones";
} // namespace Keys

constexpr const char* CasterName = "caster";
constexpr const char* TargetName = "target";
constexpr const char* PreviousName = "previous";
constexpr const char* SourceName = "source";
constexpr const char* AnyBoneName = "random";
constexpr const char* ModelExtension = ".bmd";

// The longest delay and life of a part, in seconds, the most particles a part makes at a time and the most
// times per second it makes them: more is a mistake.
constexpr double MaxSeconds = 60.0;
constexpr int MaxParticleCount = 200;
constexpr double MaxRate = 100.0;
// Growing more than this each game frame, a part would leave the map in a few frames.
constexpr double MaxSpeedUp = 2.0;
constexpr int MaxSubType = 255;
// The highest bone and buff number, and the most times a part appears.
constexpr int MaxBone = 199;
constexpr int MaxBuff = 255;
constexpr int MaxMonster = 1023;
constexpr int MaxPulses = 50;
// The most pictures in a row of a sheet.
constexpr int MaxPictureSide = 16;

const VisualPart DefaultPart{};

std::string Indexed(const std::string& field, const char* key, size_t index)
{
    return (field.empty() ? std::string() : field + ".") + key + "[" + std::to_string(index) + "]";
}

bool EndsWithModelExtension(const std::string& file)
{
    const std::string_view extension = ModelExtension;
    if (file.size() <= extension.size())
    {
        return false;
    }
    return std::equal(extension.rbegin(), extension.rend(), file.rbegin(),
                      [](char wanted, char letter) { return wanted == std::tolower(static_cast<unsigned char>(letter)); });
}

class Reader
{
public:
    Reader(const std::string& source, std::vector<ItemDataIssue>& issues) : m_source(source), m_issues(issues) {}

    void Fatal(const std::string& field, const std::string& message) const
    {
        Items::Json::AddFileIssue(m_issues, m_source, ItemDataIssue::NoItem, field, message);
    }

    void WarnAboutUnknownKeys(const OrderedJson& json, const std::string& field,
                              std::initializer_list<std::string_view> keys) const
    {
        Items::Json::KeySet known;
        for (const std::string_view key : keys)
        {
            known.emplace(key);
        }
        Items::Json::WarnAboutUnknownKeys(json, known, field.empty() ? "" : field + ".",
                                          [this](const std::string& unknown, const std::string& message)
                                          {
                                              m_issues.push_back({ItemDataIssueSeverity::Warning, m_source,
                                                                  ItemDataIssue::NoItem, ItemDataIssue::NoItem, unknown,
                                                                  message});
                                          });
    }

    // A list of {"name", "file"}; a model's file is a .bmd.
    void ReadAssets(const OrderedJson& root, const char* key, bool models, std::vector<VisualAsset>& assets) const
    {
        const auto list = root.find(key);
        if (list == root.end())
        {
            return;
        }
        if (!list->is_array())
        {
            Fatal(key, "must be a list of {\"name\", \"file\"}");
            return;
        }
        std::set<std::string, std::less<>> names;
        for (size_t i = 0; i < list->size(); ++i)
        {
            const std::string field = Indexed("", key, i);
            VisualAsset asset;
            if (ReadAsset((*list)[i], field, models, asset))
            {
                if (!names.insert(asset.name).second)
                {
                    Fatal(field + "." + Keys::Name, "\"" + asset.name + "\" is in the list more than once");
                    continue;
                }
                assets.push_back(std::move(asset));
            }
        }
    }

    bool ReadVisual(const OrderedJson& json, const std::string& field, const SkillVisualsData& data,
                    SkillVisual& visual) const
    {
        if (!json.is_object())
        {
            Fatal(field, "must be an object");
            return false;
        }
        bool ok = Items::Json::ReadNameField(json, Keys::Name, field, visual.name,
                                             [this](const std::string& at, const std::string& message)
                                             { Fatal(at, message); });
        ok = ReadSeconds(json, Keys::HitDelay, field, false, visual.hitDelay) && ok;
        ok = ReadAmount(json, Keys::AttackSpeedUp, field, visual.attackSpeedUp) && ok;
        ok = ReadAmount(json, Keys::Speed, field, visual.speed) && ok;
        ok = ReadSpeedUp(json, field, visual.speedUp) && ok;
        ok = ReadWhole(json, Keys::WhileBuff, field, 1, MaxBuff, visual.whileBuff) && ok;
        ok = ReadWhole(json, Keys::WhileMonster, field, 1, MaxMonster, visual.whileMonster) && ok;
        if (visual.whileBuff != 0 && visual.whileMonster != 0)
        {
            Fatal(field + "." + Keys::WhileMonster, std::string("not together with \"") + Keys::WhileBuff + "\"");
            ok = false;
        }
        const auto parts = json.find(Keys::Parts);
        if (parts == json.end() || !parts->is_array() || parts->empty())
        {
            Fatal(field + "." + Keys::Parts, "missing or not a list of parts");
            ok = false;
        }
        else
        {
            for (size_t i = 0; i < parts->size(); ++i)
            {
                VisualPart part;
                const std::string partField = Indexed(field, Keys::Parts, i);
                if (ReadPart((*parts)[i], partField, data, part) && CheckArrival(part, partField, visual) &&
                    CheckLasting(part, partField, visual))
                {
                    visual.parts.push_back(std::move(part));
                }
                else
                {
                    ok = false;
                }
            }
        }
        WarnAboutUnknownKeys(json, field, {Keys::Name, Keys::HitDelay, Keys::AttackSpeedUp, Keys::Speed, Keys::SpeedUp,
                                           Keys::WhileBuff, Keys::WhileMonster, Keys::Parts});
        return ok;
    }

private:
    // Only a visual with a speed has a time of arrival.
    bool CheckArrival(const VisualPart& part, const std::string& field, const SkillVisual& visual) const
    {
        if (part.onArrival && visual.speed <= 0.0)
        {
            Fatal(field + "." + Keys::OnArrival, "needs a \"speed\" of the visual");
            return false;
        }
        return true;
    }

    // A visual that plays again and again would start its sounds and effects again each time.
    bool CheckLasting(const VisualPart& part, const std::string& field, const SkillVisual& visual) const
    {
        const bool startsOnce = part.kind == VisualPartKind::Sound || part.kind == VisualPartKind::Effect;
        if ((visual.whileBuff != 0 || visual.whileMonster != 0) && startsOnce)
        {
            const char* key = visual.whileBuff != 0 ? Keys::WhileBuff : Keys::WhileMonster;
            Fatal(field, std::string("a visual with \"") + key + "\" can't have a sound or an effect");
            return false;
        }
        return true;
    }

    bool ReadAsset(const OrderedJson& json, const std::string& field, bool models, VisualAsset& asset) const
    {
        if (!json.is_object())
        {
            Fatal(field, "must be an object");
            return false;
        }
        bool ok = Items::Json::ReadNameField(json, Keys::Name, field, asset.name,
                                             [this](const std::string& at, const std::string& message)
                                             { Fatal(at, message); });
        const auto file = json.find(Keys::File);
        if (file == json.end() || !file->is_string() || file->get_ref<const std::string&>().empty() ||
            file->get_ref<const std::string&>().find('\\') != std::string::npos)
        {
            Fatal(field + "." + Keys::File, "missing or not a file of Data, with / between folders");
            ok = false;
        }
        else if (models && !EndsWithModelExtension(file->get<std::string>()))
        {
            Fatal(field + "." + Keys::File, "must be a .bmd model");
            ok = false;
        }
        else
        {
            asset.file = file->get<std::string>();
        }
        WarnAboutUnknownKeys(json, field, {Keys::Name, Keys::File});
        return ok;
    }

    // Whether the part's name is one of its kind: a sound's is a SOUND_ id, any other letters and digits.
    static bool IsAssetName(VisualPartKind kind, const std::string& name)
    {
        return kind == VisualPartKind::Sound ? Audio::SoundIds::Find(name).has_value() : Items::Json::IsName(name);
    }

    // A name of the file's own lists that the part needs, a model's or a ground texture's, must be in its list.
    bool CheckListed(const char* key, const std::string& field, const std::vector<VisualAsset>& assets,
                     const VisualPart& part) const
    {
        if (std::ranges::find(assets, part.asset, &VisualAsset::name) != assets.end())
        {
            return true;
        }
        Fatal(field + "." + key, "\"" + part.asset + "\" is no " +
                                     (part.kind == VisualPartKind::Model ? "model" : "texture") + " of the file");
        return false;
    }

    // The one key of model, sprite, particle, trail, ground, ribbon, weapon, effect and sound the part has.
    bool ReadKind(const OrderedJson& json, const std::string& field, const SkillVisualsData& data,
                  VisualPart& part) const
    {
        constexpr std::array<std::pair<const char*, VisualPartKind>, 9> kinds{{
            {Keys::Model, VisualPartKind::Model},
            {Keys::Sprite, VisualPartKind::Sprite},
            {Keys::Particle, VisualPartKind::Particle},
            {Keys::Trail, VisualPartKind::Trail},
            {Keys::Ground, VisualPartKind::Ground},
            {Keys::Ribbon, VisualPartKind::Ribbon},
            {Keys::Weapon, VisualPartKind::Weapon},
            {Keys::Effect, VisualPartKind::Effect},
            {Keys::Sound, VisualPartKind::Sound},
        }};
        int found = 0;
        for (const auto& [key, kind] : kinds)
        {
            const auto value = json.find(key);
            if (value == json.end())
            {
                continue;
            }
            ++found;
            if (!value->is_string() || !IsAssetName(kind, value->get_ref<const std::string&>()))
            {
                Fatal(field + "." + key, kind == VisualPartKind::Sound ? "must be the name of a sound, a SOUND_ id"
                                                                       : "must be a name of letters and digits");
                return false;
            }
            part.kind = kind;
            part.asset = value->get<std::string>();
        }
        if (found != 1)
        {
            Fatal(field, "must have one of model, sprite, particle, trail, ground, ribbon, weapon, effect and sound");
            return false;
        }
        if (part.kind == VisualPartKind::Model)
        {
            return CheckListed(Keys::Model, field, data.models, part);
        }
        if (part.kind == VisualPartKind::Ground)
        {
            return CheckListed(Keys::Ground, field, data.textures, part);
        }
        if (part.kind == VisualPartKind::Ribbon)
        {
            return CheckListed(Keys::Ribbon, field, data.textures, part);
        }
        if (part.kind == VisualPartKind::Weapon)
        {
            return CheckListed(Keys::Weapon, field, data.textures, part);
        }
        return true;
    }

    // Seconds up to MaxSeconds: 0 or more, or above 0 when `aboveZero`.
    bool ReadSeconds(const OrderedJson& json, const char* key, const std::string& field, bool aboveZero,
                     double& value) const
    {
        const auto found = json.find(key);
        if (found == json.end())
        {
            return true;
        }
        const bool number = found->is_number() && std::isfinite(found->get<double>());
        const double seconds = number ? found->get<double>() : -1.0;
        const bool inRange = number && seconds <= MaxSeconds && (aboveZero ? seconds > 0.0 : seconds >= 0.0);
        if (!inRange)
        {
            Fatal(field + "." + key, aboveZero ? "must be a number of seconds above 0, up to 60"
                                               : "must be a number of seconds from 0 to 60");
            return false;
        }
        value = seconds;
        return true;
    }

    bool ReadVector(const OrderedJson& json, const char* key, const std::string& field,
                    std::array<double, 3>& value) const
    {
        const auto found = json.find(key);
        if (found == json.end())
        {
            return true;
        }
        const bool numbers = found->is_array() && found->size() == value.size() &&
                             std::all_of(found->begin(), found->end(), [](const OrderedJson& each)
                                         { return each.is_number() && std::isfinite(each.get<double>()); });
        if (!numbers)
        {
            Fatal(field + "." + key, "must be a list of three numbers");
            return false;
        }
        for (size_t i = 0; i < value.size(); ++i)
        {
            value[i] = (*found)[i].get<double>();
        }
        return true;
    }

    // A number, [from, to] or [from, middle, to]; none below 0.
    bool ReadRange(const OrderedJson& json, const char* key, const std::string& field, VisualRange& value) const
    {
        const auto found = json.find(key);
        if (found == json.end())
        {
            return true;
        }
        const auto amount = [](const OrderedJson& each)
        { return each.is_number() && std::isfinite(each.get<double>()) && each.get<double>() >= 0.0; };
        if (amount(*found))
        {
            value = {.from = found->get<double>(), .to = found->get<double>()};
            return true;
        }
        if (found->is_array() && (found->size() == 2 || found->size() == 3) &&
            std::all_of(found->begin(), found->end(), amount))
        {
            value = {.from = found->front().get<double>(), .to = found->back().get<double>()};
            if (found->size() == 3)
            {
                value.middle = (*found)[1].get<double>();
            }
            return true;
        }
        Fatal(field + "." + key, "must be a number of 0 or more, [from, to] or [from, middle, to]");
        return false;
    }

    bool ReadBool(const OrderedJson& json, const char* key, const std::string& field, bool& value) const
    {
        const auto found = json.find(key);
        if (found == json.end())
        {
            return true;
        }
        if (!found->is_boolean())
        {
            Fatal(field + "." + key, "must be true or false");
            return false;
        }
        value = found->get<bool>();
        return true;
    }

    bool ReadWhole(const OrderedJson& json, const char* key, const std::string& field, int low, int high,
                   int& value) const
    {
        const auto found = json.find(key);
        if (found == json.end())
        {
            return true;
        }
        if (!found->is_number_integer() || found->get<long long>() < low || found->get<long long>() > high)
        {
            Fatal(field + "." + key, "must be a whole number from " + std::to_string(low) + " to " +
                                         std::to_string(high));
            return false;
        }
        value = found->get<int>();
        return true;
    }

    bool ReadAnchor(const OrderedJson& json, const std::string& field, VisualAnchor& value) const
    {
        const auto found = json.find(Keys::At);
        if (found == json.end())
        {
            return true;
        }
        if (found->is_string() && *found == CasterName)
        {
            value = VisualAnchor::Caster;
            return true;
        }
        if (found->is_string() && *found == TargetName)
        {
            value = VisualAnchor::Target;
            return true;
        }
        if (found->is_string() && *found == PreviousName)
        {
            value = VisualAnchor::Previous;
            return true;
        }
        if (found->is_string() && *found == SourceName)
        {
            value = VisualAnchor::Source;
            return true;
        }
        Fatal(field + "." + Keys::At, std::string("must be \"") + CasterName + "\", \"" + TargetName + "\", \"" +
                                          PreviousName + "\" or \"" + SourceName + "\"");
        return false;
    }

    // Any number.
    bool ReadNumber(const OrderedJson& json, const char* key, const std::string& field, double& value) const
    {
        const auto found = json.find(key);
        if (found == json.end())
        {
            return true;
        }
        if (!found->is_number() || !std::isfinite(found->get<double>()))
        {
            Fatal(field + "." + key, "must be a number");
            return false;
        }
        value = found->get<double>();
        return true;
    }

    // How many times faster something gets each game frame.
    bool ReadSpeedUp(const OrderedJson& json, const std::string& field, double& value) const
    {
        const auto found = json.find(Keys::SpeedUp);
        if (found == json.end())
        {
            return true;
        }
        const bool number = found->is_number() && std::isfinite(found->get<double>());
        if (!number || found->get<double>() <= 0.0 || found->get<double>() > MaxSpeedUp)
        {
            Fatal(field + "." + Keys::SpeedUp, "must be a number above 0, up to 2");
            return false;
        }
        value = found->get<double>();
        return true;
    }

    // How high above the target a part ends: any number, or unset.
    bool ReadGoalHeight(const OrderedJson& json, const std::string& field, VisualPart& part) const
    {
        double height = 0.0;
        if (!ReadNumber(json, Keys::GoalHeight, field, height))
        {
            return false;
        }
        if (json.contains(Keys::GoalHeight))
        {
            part.goalHeight = height;
        }
        return true;
    }

    // A list of colors, one for each mesh of a glowing model.
    bool ReadMeshColors(const OrderedJson& json, const std::string& field, VisualPart& part) const
    {
        const auto found = json.find(Keys::MeshColors);
        if (found == json.end())
        {
            return true;
        }
        if (part.kind != VisualPartKind::Model || (!part.glow && !part.subtract))
        {
            Fatal(field + "." + Keys::MeshColors, "is only for a model with glow or subtract");
            return false;
        }
        const auto isColor = [](const OrderedJson& color)
        {
            return color.is_array() && color.size() == 3 &&
                   std::all_of(color.begin(), color.end(), [](const OrderedJson& each)
                               { return each.is_number() && std::isfinite(each.get<double>()); });
        };
        if (!found->is_array() || found->empty() || !std::all_of(found->begin(), found->end(), isColor))
        {
            Fatal(field + "." + Keys::MeshColors, "must be a list of colors of three numbers");
            return false;
        }
        for (const OrderedJson& color : *found)
        {
            part.meshColors.push_back(color.get<std::array<double, 3>>());
        }
        return true;
    }

    // Whether a part darkens what is behind it: only one that is drawn every frame, and in place of glowing.
    bool ReadSubtract(const OrderedJson& json, const std::string& field, VisualPart& part) const
    {
        if (!ReadBool(json, Keys::Subtract, field, part.subtract))
        {
            return false;
        }
        const bool drawn = part.kind == VisualPartKind::Model || part.kind == VisualPartKind::Sprite ||
                           part.kind == VisualPartKind::Ground || part.kind == VisualPartKind::Ribbon;
        if (part.subtract && (!drawn || part.glow))
        {
            Fatal(field + "." + Keys::Subtract,
                  drawn ? "a part can't have both glow and subtract" : "is only for a model, sprite, ground or ribbon");
            return false;
        }
        return true;
    }

    // A bone by its number or, when `any` is allowed, "random".
    bool ReadBone(const OrderedJson& json, const char* key, const std::string& field, bool any,
                  std::optional<int>& value) const
    {
        const auto found = json.find(key);
        if (found == json.end())
        {
            return true;
        }
        if (any && found->is_string() && *found == AnyBoneName)
        {
            value = AnyBone;
            return true;
        }
        int bone = 0;
        if (!ReadWhole(json, key, field, 0, MaxBone, bone))
        {
            return false;
        }
        value = bone;
        return true;
    }

    // A weapon hangs from a bone of its own, picked by its number.
    bool CheckWeaponBone(const std::string& field, const VisualPart& part) const
    {
        if (part.kind == VisualPartKind::Weapon && part.bone.value_or(AnyBone) == AnyBone)
        {
            Fatal(field + "." + Keys::Bone, "a weapon must have the number of the bone it hangs from");
            return false;
        }
        return true;
    }

    // The bone a model at a bone points to.
    bool ReadPointsTo(const OrderedJson& json, const std::string& field, VisualPart& part) const
    {
        if (!ReadBone(json, Keys::PointsTo, field, false, part.pointsTo))
        {
            return false;
        }
        if (part.pointsTo && (part.kind != VisualPartKind::Model || !part.bone))
        {
            Fatal(field + "." + Keys::PointsTo, "is only for a model with a bone");
            return false;
        }
        return true;
    }

    // How far along the weapon drawn again a sprite stands.
    bool ReadOnWeapon(const OrderedJson& json, const std::string& field, VisualPart& part) const
    {
        const auto found = json.find(Keys::OnWeapon);
        if (found == json.end())
        {
            return true;
        }
        const double along = found->is_number() ? found->get<double>() : -1.0;
        if (part.kind != VisualPartKind::Sprite || along < 0.0 || along > 1.0)
        {
            Fatal(field + "." + Keys::OnWeapon, "is only for a sprite, and must be a number from 0 to 1");
            return false;
        }
        part.onWeapon = along;
        return true;
    }

    // A sheet of pictures: [how many in a row, how many in all, how many per second].
    bool ReadPictures(const OrderedJson& json, const std::string& field, VisualPart& part) const
    {
        const auto found = json.find(Keys::Pictures);
        if (found == json.end())
        {
            return true;
        }
        const bool blended = part.kind == VisualPartKind::Model && (part.glow || part.subtract);
        if (part.kind != VisualPartKind::Sprite && !blended)
        {
            Fatal(field + "." + Keys::Pictures, "is only for a sprite, or a model with glow or subtract");
            return false;
        }
        const bool shaped = found->is_array() && found->size() == 3 && (*found)[0].is_number_integer() &&
                            (*found)[1].is_number_integer() && (*found)[2].is_number();
        const double side = shaped ? (*found)[0].get<double>() : 0.0;
        const double count = shaped ? (*found)[1].get<double>() : 0.0;
        const double perSecond = shaped ? (*found)[2].get<double>() : 0.0;
        if (side < 1 || side > MaxPictureSide || count < 1 || count > side * side || perSecond <= 0.0 ||
            perSecond > MaxRate)
        {
            Fatal(field + "." + Keys::Pictures,
                  "must be [pictures in a row from 1 to 16, pictures in all, pictures per second up to 100]");
            return false;
        }
        part.pictures = {.side = static_cast<int>(side), .count = static_cast<int>(count), .perSecond = perSecond};
        return true;
    }

    // What only a ribbon has: its tail, how often its texture repeats and whether it is two strips that cross. A model
    // can jump about as a ribbon does.
    bool ReadRibbon(const OrderedJson& json, const std::string& field, VisualPart& part) const
    {
        bool ok = ReadSeconds(json, Keys::Tail, field, false, part.tail);
        ok = ReadNumber(json, Keys::Repeat, field, part.repeat) && ok;
        ok = ReadAmount(json, Keys::Jitter, field, part.jitter) && ok;
        ok = ReadBool(json, Keys::Cross, field, part.cross) && ok;
        if (json.contains(Keys::Jitter) && part.kind != VisualPartKind::Ribbon && part.kind != VisualPartKind::Model)
        {
            Fatal(field + "." + Keys::Jitter, "is only for a ribbon or a model");
            ok = false;
        }
        for (const char* key : {Keys::Tail, Keys::Repeat, Keys::Cross})
        {
            if (json.contains(key) && part.kind != VisualPartKind::Ribbon)
            {
                Fatal(field + "." + key, "is only for a ribbon");
                ok = false;
            }
        }
        return ok;
    }

    // How many times per second a part makes its particles or trails.
    bool ReadRate(const OrderedJson& json, const std::string& field, VisualPart& part) const
    {
        const auto found = json.find(Keys::Rate);
        if (found == json.end())
        {
            return true;
        }
        const bool makes = part.kind == VisualPartKind::Particle || part.kind == VisualPartKind::Trail;
        const bool number = found->is_number() && std::isfinite(found->get<double>());
        if (!makes || !number || found->get<double>() < 0.0 || found->get<double>() > MaxRate)
        {
            Fatal(field + "." + Keys::Rate,
                  makes ? "must be a number from 0 to 100" : "is only for a particle or trail");
            return false;
        }
        part.rate = found->get<double>();
        return true;
    }

    // Whether a part's particles or trails start at its character's bones.
    bool ReadAtBones(const OrderedJson& json, const std::string& field, VisualPart& part) const
    {
        if (!ReadBool(json, Keys::AtBones, field, part.atBones))
        {
            return false;
        }
        if (part.atBones && part.kind != VisualPartKind::Particle && part.kind != VisualPartKind::Trail &&
            part.kind != VisualPartKind::Sprite)
        {
            Fatal(field + "." + Keys::AtBones, "is only for a particle, trail or sprite");
            return false;
        }
        return true;
    }

    // A number of 0 or more.
    bool ReadAmount(const OrderedJson& json, const char* key, const std::string& field, double& value) const
    {
        const auto found = json.find(key);
        if (found == json.end())
        {
            return true;
        }
        if (!found->is_number() || !std::isfinite(found->get<double>()) || found->get<double>() < 0.0)
        {
            Fatal(field + "." + key, "must be a number of 0 or more");
            return false;
        }
        value = found->get<double>();
        return true;
    }

    bool ReadPart(const OrderedJson& json, const std::string& field, const SkillVisualsData& data,
                  VisualPart& part) const
    {
        if (!json.is_object())
        {
            Fatal(field, "must be an object");
            return false;
        }
        bool ok = ReadKind(json, field, data, part);
        ok = ReadAnchor(json, field, part.anchor) && ok;
        ok = ReadBone(json, Keys::Bone, field, true, part.bone) && ok;
        ok = CheckWeaponBone(field, part) && ok;
        ok = ReadPointsTo(json, field, part) && ok;
        ok = ReadOnWeapon(json, field, part) && ok;
        ok = ReadBool(json, Keys::Follow, field, part.follow) && ok;
        ok = ReadBool(json, Keys::Travel, field, part.travel) && ok;
        if (part.travel && part.anchor == VisualAnchor::Target)
        {
            Fatal(field + "." + Keys::Travel, "a part that travels goes to the target: it can't start there");
            ok = false;
        }
        ok = ReadBool(json, Keys::ToCaster, field, part.toCaster) && ok;
        if (part.toCaster && !part.travel)
        {
            Fatal(field + "." + Keys::ToCaster, std::string("needs \"") + Keys::Travel + "\"");
            ok = false;
        }
        ok = ReadGoalHeight(json, field, part) && ok;
        ok = ReadBone(json, Keys::GoalBone, field, false, part.goalBone) && ok;
        ok = ReadVector(json, Keys::Bend, field, part.bend) && ok;
        ok = ReadBool(json, Keys::OnArrival, field, part.onArrival) && ok;
        ok = ReadBool(json, Keys::FirstOnly, field, part.firstOnly) && ok;
        ok = ReadBool(json, Keys::Source, field, part.source) && ok;
        ok = ReadSeconds(json, Keys::Delay, field, false, part.delay) && ok;
        ok = ReadSeconds(json, Keys::Duration, field, true, part.duration) && ok;
        ok = ReadVector(json, Keys::Offset, field, part.offset) && ok;
        ok = ReadVector(json, Keys::Velocity, field, part.velocity) && ok;
        ok = ReadSpeedUp(json, field, part.speedUp) && ok;
        ok = ReadVector(json, Keys::Angle, field, part.angle) && ok;
        ok = ReadVector(json, Keys::Spin, field, part.spin) && ok;
        ok = ReadNumber(json, Keys::Orbit, field, part.orbit) && ok;
        ok = ReadNumber(json, Keys::Swirl, field, part.swirl) && ok;
        ok = ReadVector(json, Keys::Center, field, part.center) && ok;
        ok = ReadRange(json, Keys::Scale, field, part.scale) && ok;
        ok = ReadRange(json, Keys::Alpha, field, part.alpha) && ok;
        ok = ReadWhole(json, Keys::Pulses, field, 0, MaxPulses, part.pulses) && ok;
        ok = ReadVector(json, Keys::Color, field, part.color) && ok;
        ok = ReadBool(json, Keys::Glow, field, part.glow) && ok;
        ok = ReadSubtract(json, field, part) && ok;
        ok = ReadMeshColors(json, field, part) && ok;
        ok = ReadNumber(json, Keys::Scroll, field, part.scroll) && ok;
        ok = ReadRibbon(json, field, part) && ok;
        ok = ReadPictures(json, field, part) && ok;
        ok = ReadAmount(json, Keys::AnimationSpeed, field, part.animationSpeed) && ok;
        ok = ReadWhole(json, Keys::Count, field, 1, MaxParticleCount, part.count) && ok;
        ok = ReadWhole(json, Keys::SubType, field, 0, MaxSubType, part.subType) && ok;
        ok = ReadRate(json, field, part) && ok;
        ok = ReadVector(json, Keys::Spread, field, part.spread) && ok;
        ok = ReadVector(json, Keys::AngleSpread, field, part.angleSpread) && ok;
        ok = ReadAtBones(json, field, part) && ok;
        WarnAboutUnknownKeys(json, field,
                             {Keys::Model,    Keys::Sprite, Keys::Particle,       Keys::Ground, Keys::Sound,
                              Keys::At,       Keys::Follow, Keys::Travel,         Keys::Delay,  Keys::Duration,
                              Keys::Offset,   Keys::Angle,  Keys::Spin,           Keys::Scale,  Keys::Alpha,
                              Keys::Color,    Keys::Glow,   Keys::AnimationSpeed, Keys::Count,  Keys::SubType,
                              Keys::Trail,    Keys::Orbit,  Keys::Rate,           Keys::Spread, Keys::AngleSpread,
                              Keys::Velocity, Keys::AtBones, Keys::OnWeapon, Keys::Ribbon,        Keys::Effect, Keys::GoalHeight,
                              Keys::Bend,     Keys::OnArrival, Keys::FirstOnly,   Keys::Source, Keys::SpeedUp,
                              Keys::MeshColors, Keys::Scroll, Keys::Tail,         Keys::Repeat, Keys::Jitter,
                              Keys::Center,   Keys::Bone,   Keys::GoalBone,       Keys::Swirl,  Keys::Pulses,
                              Keys::Subtract, Keys::Cross,  Keys::PointsTo,       Keys::Pictures,
                              Keys::Weapon,   Keys::ToCaster});
        return ok;
    }

    const std::string& m_source;
    std::vector<ItemDataIssue>& m_issues;
};

const char* KindKey(VisualPartKind kind)
{
    switch (kind)
    {
    case VisualPartKind::Sprite:
        return Keys::Sprite;
    case VisualPartKind::Particle:
        return Keys::Particle;
    case VisualPartKind::Trail:
        return Keys::Trail;
    case VisualPartKind::Ground:
        return Keys::Ground;
    case VisualPartKind::Ribbon:
        return Keys::Ribbon;
    case VisualPartKind::Weapon:
        return Keys::Weapon;
    case VisualPartKind::Effect:
        return Keys::Effect;
    case VisualPartKind::Sound:
        return Keys::Sound;
    case VisualPartKind::Model:
    default:
        return Keys::Model;
    }
}

OrderedJson WriteRange(const VisualRange& range)
{
    if (range.middle)
    {
        const std::array<double, 3> values{range.from, *range.middle, range.to};
        return Items::ModelJson::WriteNumbers(values);
    }
    if (range.from == range.to)
    {
        return Items::ModelJson::WriteNumber(range.from);
    }
    const std::array<double, 2> ends{range.from, range.to};
    return Items::ModelJson::WriteNumbers(ends);
}

OrderedJson WritePart(const VisualPart& part)
{
    OrderedJson json = OrderedJson::object();
    json[KindKey(part.kind)] = part.asset;
    if (part.anchor == VisualAnchor::Target)
    {
        json[Keys::At] = TargetName;
    }
    else if (part.anchor == VisualAnchor::Previous)
    {
        json[Keys::At] = PreviousName;
    }
    else if (part.anchor == VisualAnchor::Source)
    {
        json[Keys::At] = SourceName;
    }
    const auto writeBone = [&json](const char* key, const std::optional<int>& bone)
    {
        if (bone)
        {
            json[key] = *bone == AnyBone ? OrderedJson(AnyBoneName) : OrderedJson(*bone);
        }
    };
    writeBone(Keys::Bone, part.bone);
    writeBone(Keys::PointsTo, part.pointsTo);
    if (part.onWeapon)
    {
        json[Keys::OnWeapon] = Items::ModelJson::WriteNumber(*part.onWeapon);
    }
    if (part.follow)
    {
        json[Keys::Follow] = true;
    }
    if (part.travel)
    {
        json[Keys::Travel] = true;
    }
    if (part.toCaster)
    {
        json[Keys::ToCaster] = true;
    }
    const auto writeNumber = [&json](const char* key, double value, double unset)
    {
        if (value != unset)
        {
            json[key] = Items::ModelJson::WriteNumber(value);
        }
    };
    const auto writeVector = [&json](const char* key, const std::array<double, 3>& value,
                                     const std::array<double, 3>& unset)
    {
        if (value != unset)
        {
            json[key] = Items::ModelJson::WriteNumbers(value);
        }
    };
    if (part.goalHeight)
    {
        json[Keys::GoalHeight] = Items::ModelJson::WriteNumber(*part.goalHeight);
    }
    writeBone(Keys::GoalBone, part.goalBone);
    writeVector(Keys::Bend, part.bend, DefaultPart.bend);
    const auto writeFlag = [&json](const char* key, bool value)
    {
        if (value)
        {
            json[key] = true;
        }
    };
    writeFlag(Keys::OnArrival, part.onArrival);
    writeFlag(Keys::FirstOnly, part.firstOnly);
    writeFlag(Keys::Source, part.source);
    writeNumber(Keys::Delay, part.delay, DefaultPart.delay);
    writeNumber(Keys::Duration, part.duration, DefaultPart.duration);
    writeVector(Keys::Offset, part.offset, DefaultPart.offset);
    writeVector(Keys::Velocity, part.velocity, DefaultPart.velocity);
    writeNumber(Keys::SpeedUp, part.speedUp, DefaultPart.speedUp);
    writeVector(Keys::Angle, part.angle, DefaultPart.angle);
    writeVector(Keys::Spin, part.spin, DefaultPart.spin);
    writeNumber(Keys::Orbit, part.orbit, DefaultPart.orbit);
    writeNumber(Keys::Swirl, part.swirl, DefaultPart.swirl);
    writeVector(Keys::Center, part.center, DefaultPart.center);
    if (part.scale != DefaultPart.scale)
    {
        json[Keys::Scale] = WriteRange(part.scale);
    }
    if (part.alpha != DefaultPart.alpha)
    {
        json[Keys::Alpha] = WriteRange(part.alpha);
    }
    if (part.pulses != DefaultPart.pulses)
    {
        json[Keys::Pulses] = part.pulses;
    }
    writeVector(Keys::Color, part.color, DefaultPart.color);
    if (part.glow)
    {
        json[Keys::Glow] = true;
    }
    writeFlag(Keys::Subtract, part.subtract);
    if (!part.meshColors.empty())
    {
        json[Keys::MeshColors] = OrderedJson::array();
        for (const std::array<double, 3>& color : part.meshColors)
        {
            json[Keys::MeshColors].push_back(Items::ModelJson::WriteNumbers(color));
        }
    }
    writeNumber(Keys::Scroll, part.scroll, DefaultPart.scroll);
    writeNumber(Keys::Tail, part.tail, DefaultPart.tail);
    writeNumber(Keys::Repeat, part.repeat, DefaultPart.repeat);
    writeFlag(Keys::Cross, part.cross);
    writeNumber(Keys::Jitter, part.jitter, DefaultPart.jitter);
    if (part.pictures != DefaultPart.pictures)
    {
        json[Keys::Pictures] = OrderedJson::array(
            {part.pictures.side, part.pictures.count, Items::ModelJson::WriteNumber(part.pictures.perSecond)});
    }
    writeNumber(Keys::AnimationSpeed, part.animationSpeed, DefaultPart.animationSpeed);
    if (part.count != DefaultPart.count)
    {
        json[Keys::Count] = part.count;
    }
    if (part.subType != DefaultPart.subType)
    {
        json[Keys::SubType] = part.subType;
    }
    writeNumber(Keys::Rate, part.rate, DefaultPart.rate);
    writeVector(Keys::Spread, part.spread, DefaultPart.spread);
    writeVector(Keys::AngleSpread, part.angleSpread, DefaultPart.angleSpread);
    if (part.atBones)
    {
        json[Keys::AtBones] = true;
    }
    return json;
}

OrderedJson WriteAssets(const std::vector<VisualAsset>& assets)
{
    OrderedJson list = OrderedJson::array();
    for (const VisualAsset& asset : assets)
    {
        OrderedJson json = OrderedJson::object();
        json[Keys::Name] = asset.name;
        json[Keys::File] = asset.file;
        list.push_back(std::move(json));
    }
    return list;
}
} // namespace

void ReadSkillVisualsJson(std::string_view text, const std::string& source, SkillVisualsData& data,
                          std::vector<ItemDataIssue>& issues)
{
    OrderedJson root;
    if (!Items::Json::ReadFileVersion(text, source, SkillVisualsFormatVersion, root, issues))
    {
        return;
    }
    const Reader reader(source, issues);
    reader.ReadAssets(root, Keys::Models, true, data.models);
    reader.ReadAssets(root, Keys::Textures, false, data.textures);
    const auto visuals = root.find(Keys::Visuals);
    if (visuals == root.end() || !visuals->is_array())
    {
        reader.Fatal(Keys::Visuals, "missing or not a list of visuals");
    }
    else
    {
        std::set<std::string, std::less<>> names;
        for (size_t i = 0; i < visuals->size(); ++i)
        {
            const std::string field = Indexed("", Keys::Visuals, i);
            SkillVisual visual;
            if (!reader.ReadVisual((*visuals)[i], field, data, visual))
            {
                continue;
            }
            if (!names.insert(visual.name).second)
            {
                reader.Fatal(field + "." + Keys::Name, "\"" + visual.name + "\" is in the list more than once");
                continue;
            }
            data.visuals.push_back(std::move(visual));
        }
    }
    reader.WarnAboutUnknownKeys(root, "",
                                {Items::Json::Keys::FormatVersion, Keys::Models, Keys::Textures, Keys::Visuals});
}

std::string WriteSkillVisualsJson(const SkillVisualsData& data)
{
    OrderedJson visuals = OrderedJson::array();
    for (const SkillVisual& visual : data.visuals)
    {
        OrderedJson json = OrderedJson::object();
        json[Keys::Name] = visual.name;
        if (visual.hitDelay != 0.0)
        {
            json[Keys::HitDelay] = Items::ModelJson::WriteNumber(visual.hitDelay);
        }
        if (visual.attackSpeedUp != 0.0)
        {
            json[Keys::AttackSpeedUp] = Items::ModelJson::WriteNumber(visual.attackSpeedUp);
        }
        if (visual.speed != 0.0)
        {
            json[Keys::Speed] = Items::ModelJson::WriteNumber(visual.speed);
        }
        if (visual.speedUp != 1.0)
        {
            json[Keys::SpeedUp] = Items::ModelJson::WriteNumber(visual.speedUp);
        }
        if (visual.whileBuff != 0)
        {
            json[Keys::WhileBuff] = visual.whileBuff;
        }
        if (visual.whileMonster != 0)
        {
            json[Keys::WhileMonster] = visual.whileMonster;
        }
        OrderedJson parts = OrderedJson::array();
        for (const VisualPart& part : visual.parts)
        {
            parts.push_back(WritePart(part));
        }
        json[Keys::Parts] = std::move(parts);
        visuals.push_back(std::move(json));
    }
    OrderedJson root;
    root[Items::Json::Keys::FormatVersion] = SkillVisualsFormatVersion;
    root[Keys::Models] = WriteAssets(data.models);
    root[Keys::Textures] = WriteAssets(data.textures);
    root[Keys::Visuals] = std::move(visuals);
    std::string text = root.dump(Items::Json::Indent, ' ', false, OrderedJson::error_handler_t::replace);
    for (const char* key : {Keys::Models, Keys::Textures, Keys::Parts})
    {
        text = Items::Json::PutListEntriesOnOneLine(text, key);
    }
    return text + "\n";
}

void ValidateSkillVisualEffectTypes(const SkillVisualsData& data, const EffectTypeLookups& types,
                                    const std::string& source, std::vector<ItemDataIssue>& issues)
{
    for (size_t v = 0; v < data.visuals.size(); ++v)
    {
        const SkillVisual& visual = data.visuals[v];
        for (size_t p = 0; p < visual.parts.size(); ++p)
        {
            const VisualPart& part = visual.parts[p];
            const std::string field = Indexed(Indexed("", Keys::Visuals, v), Keys::Parts, p);
            const bool texture = std::ranges::find(data.textures, part.asset, &VisualAsset::name) != data.textures.end();
            if (part.kind == VisualPartKind::Sprite && !texture && !types.isSprite(part.asset))
            {
                Items::Json::AddFileIssue(issues, source, ItemDataIssue::NoItem, field + "." + Keys::Sprite,
                                          "\"" + part.asset + "\" is no texture of the file and no sprite type");
            }
            else if (part.kind == VisualPartKind::Particle && !types.isParticle(part.asset))
            {
                Items::Json::AddFileIssue(issues, source, ItemDataIssue::NoItem, field + "." + Keys::Particle,
                                          "\"" + part.asset + "\" is no particle type");
            }
            else if (part.kind == VisualPartKind::Trail && !types.isJoint(part.asset))
            {
                Items::Json::AddFileIssue(issues, source, ItemDataIssue::NoItem, field + "." + Keys::Trail,
                                          "\"" + part.asset + "\" is no joint type");
            }
            else if (part.kind == VisualPartKind::Effect && !types.isEffect(part.asset))
            {
                Items::Json::AddFileIssue(issues, source, ItemDataIssue::NoItem, field + "." + Keys::Effect,
                                          "\"" + part.asset + "\" is no effect type");
            }
        }
    }
}

const SkillVisual* FindSkillVisual(const SkillVisualsData& data, std::string_view name)
{
    const auto found = std::ranges::find(data.visuals, name, &SkillVisual::name);
    return found != data.visuals.end() ? &*found : nullptr;
}
} // namespace Data::Skills
