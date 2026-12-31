#include "stdafx.h"

#include "doctest.h"

#include "Data/DataHandler/EffectData/EffectTypeStorage.h"
#include "Data/DataHandler/SkillData/SkillVisualStorage.h"
#include "Data/DataHandler/TextFile.h"
#include "Data/GameData/SkillData/SkillDefinition.h"
#include "Data/GameData/SkillData/SkillVisualsJson.h"
#include "Data/GameData/SkillData/SkillsJson.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace
{
using Data::Items::ItemDataIssue;
using Data::Items::ItemDataIssueSeverity;
using Data::Skills::SkillVisualsData;
using Data::Skills::VisualAnchor;
using Data::Skills::VisualPart;
using Data::Skills::VisualPartKind;

struct ReadResult
{
    SkillVisualsData data;
    std::vector<ItemDataIssue> issues;
};

ReadResult Read(std::string_view text)
{
    ReadResult result;
    Data::Skills::ReadSkillVisualsJson(text, "SkillVisuals.json", result.data, result.issues);
    return result;
}

// A file with one model "ring", one texture "floor" and one visual "v" of the given parts.
ReadResult ReadParts(const std::string& parts)
{
    return Read(R"({"formatVersion": 1, "models": [{"name": "ring", "file": "Effect/Ring.bmd"}],
                    "textures": [{"name": "floor", "file": "Effect/Floor.jpg"}],
                    "visuals": [{"name": "v", "parts": [)" +
                parts + "]}]}");
}

std::string FatalField(const std::vector<ItemDataIssue>& issues)
{
    const auto fatal = std::ranges::find(issues, ItemDataIssueSeverity::Fatal, &ItemDataIssue::severity);
    return fatal != issues.end() ? fatal->field : "";
}

bool HasWarning(const std::vector<ItemDataIssue>& issues)
{
    return std::ranges::find(issues, ItemDataIssueSeverity::Warning, &ItemDataIssue::severity) != issues.end();
}

bool IsSpriteType(std::string_view name)
{
    return name == "flare";
}

bool IsParticleType(std::string_view name)
{
    return name == "spark";
}

bool IsJointType(std::string_view name)
{
    return name == "pinLight";
}

bool IsEffectType(std::string_view name)
{
    return name == "stone";
}
} // namespace

TEST_CASE("SkillVisuals.json: a part reads with its values and the defaults for the rest [data][skills]")
{
    const ReadResult result = ReadParts(
        R"({"model": "ring", "at": "target", "follow": true, "delay": 0.2, "duration": 1.5, "offset": [1, 2, 3],
            "angle": [0, 90, 0], "spin": [0, 0, 360], "scale": [0.5, 2], "alpha": 0.5, "color": [1, 0.5, 0],
            "glow": true, "animationSpeed": 0.5},
           {"particle": "spark", "count": 12, "subType": 3})");
    REQUIRE(result.issues.empty());
    REQUIRE(result.data.visuals.size() == 1);
    const std::vector<VisualPart>& parts = result.data.visuals.front().parts;
    REQUIRE(parts.size() == 2);
    const VisualPart& model = parts[0];
    CHECK(model.kind == VisualPartKind::Model);
    CHECK(model.asset == "ring");
    CHECK(model.anchor == VisualAnchor::Target);
    CHECK(model.follow);
    CHECK(model.delay == doctest::Approx(0.2));
    CHECK(model.duration == doctest::Approx(1.5));
    CHECK(model.offset == std::array<double, 3>{1, 2, 3});
    CHECK(model.spin == std::array<double, 3>{0, 0, 360});
    CHECK(model.scale.from == doctest::Approx(0.5));
    CHECK(model.scale.to == doctest::Approx(2));
    CHECK(model.alpha.from == doctest::Approx(0.5));
    CHECK(model.alpha.to == doctest::Approx(0.5));
    CHECK(model.glow);
    CHECK(model.animationSpeed == doctest::Approx(0.5));
    const VisualPart& particle = parts[1];
    CHECK(particle.kind == VisualPartKind::Particle);
    CHECK(particle.anchor == VisualAnchor::Caster);
    CHECK_FALSE(particle.follow);
    CHECK(particle.duration == doctest::Approx(1));
    CHECK(particle.count == 12);
    CHECK(particle.subType == 3);
}

TEST_CASE("SkillVisuals.json: what it writes reads back the same, with the defaults left out [data][skills]")
{
    const ReadResult result = ReadParts(
        R"({"model": "ring", "follow": true, "travel": true, "scale": [0.5, 2], "alpha": [1, 0], "glow": true},
           {"sprite": "flare", "at": "target", "delay": 0.3},
           {"particle": "spark"})");
    REQUIRE(result.issues.empty());
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(result.data.visuals.front().parts.front().travel);
    CHECK(text.find(R"("follow": true, "travel": true)") != std::string::npos);
    CHECK(text.find(R"({"sprite": "flare", "at": "target", "delay": 0.3})") != std::string::npos);
    CHECK(text.find(R"({"particle": "spark"})") != std::string::npos);
    CHECK(text.find(R"({"name": "ring", "file": "Effect/Ring.bmd"})") != std::string::npos);
    const ReadResult again = Read(text);
    CHECK(again.issues.empty());
    CHECK(again.data == result.data);
    CHECK(Data::Skills::WriteSkillVisualsJson(again.data) == text);
}

TEST_CASE("SkillVisuals.json: a ground part draws a texture of the file and a sound part plays a sound [data][skills]")
{
    const ReadResult result = ReadParts(R"({"ground": "floor", "follow": true, "scale": [2, 7.5], "alpha": [1, 0]},
           {"sound": "SOUND_GROWLANCER_SPIN_STEP_HIT", "at": "target", "delay": 0.3})");
    REQUIRE(result.issues.empty());
    const std::vector<VisualPart>& parts = result.data.visuals.front().parts;
    REQUIRE(parts.size() == 2);
    CHECK(parts[0].kind == VisualPartKind::Ground);
    CHECK(parts[0].asset == "floor");
    CHECK(parts[0].scale.to == doctest::Approx(7.5));
    CHECK(parts[1].kind == VisualPartKind::Sound);
    CHECK(parts[1].asset == "SOUND_GROWLANCER_SPIN_STEP_HIT");
    CHECK(parts[1].delay == doctest::Approx(0.3));

    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(R"({"ground": "floor", "follow": true, "scale": [2, 7.5], "alpha": [1, 0]})") != std::string::npos);
    CHECK(text.find(R"({"sound": "SOUND_GROWLANCER_SPIN_STEP_HIT", "at": "target", "delay": 0.3})") !=
          std::string::npos);
    CHECK(Read(text).data == result.data);

    // A ground texture must be of the file, as a model is; a sound must be a SOUND_ id.
    CHECK(FatalField(ReadParts(R"({"ground": "flare"})").issues) == "visuals[0].parts[0].ground");
    CHECK(FatalField(ReadParts(R"({"ground": "ring"})").issues) == "visuals[0].parts[0].ground");
    CHECK(FatalField(ReadParts(R"({"sound": "SOUND_NOTHING"})").issues) == "visuals[0].parts[0].sound");
    CHECK(FatalField(ReadParts(R"({"sound": "SOUND_GROWLANCER_WRATH", "ground": "floor"})").issues) ==
          "visuals[0].parts[0]");
}

TEST_CASE("SkillVisuals.json: a particle or trail part can make them again and again around its place [data][skills]")
{
    const std::string trail =
        R"({"trail": "pinLight", "follow": true, "duration": 0.8, "offset": [0, 200, 0], )"
        R"("angle": [0, 0, 80], "orbit": -500, "scale": 6, "count": 10, "subType": 5, "rate": 25, )"
        R"("spread": [50, 50, 0], "angleSpread": [30, 0, 10]})";
    const ReadResult result =
        ReadParts(trail + R"(, {"particle": "spark", "rate": 12.5}, {"model": "ring", "orbit": 90})");
    REQUIRE(result.issues.empty());
    const std::vector<VisualPart>& parts = result.data.visuals.front().parts;
    REQUIRE(parts.size() == 3);
    CHECK(parts[0].kind == VisualPartKind::Trail);
    CHECK(parts[0].asset == "pinLight");
    CHECK(parts[0].orbit == doctest::Approx(-500));
    CHECK(parts[0].rate == doctest::Approx(25));
    CHECK(parts[0].spread == std::array<double, 3>{50, 50, 0});
    CHECK(parts[0].angleSpread == std::array<double, 3>{30, 0, 10});
    CHECK(parts[1].rate == doctest::Approx(12.5));
    CHECK(parts[1].orbit == doctest::Approx(0));
    CHECK(parts[2].orbit == doctest::Approx(90));

    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(trail) != std::string::npos);
    CHECK(Read(text).data == result.data);

    CHECK(FatalField(ReadParts(R"({"trail": "pinLight", "rate": 101})").issues) == "visuals[0].parts[0].rate");
    CHECK(FatalField(ReadParts(R"({"trail": "pinLight", "rate": -1})").issues) == "visuals[0].parts[0].rate");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "rate": 5})").issues) == "visuals[0].parts[0].rate");
    CHECK(FatalField(ReadParts(R"({"trail": "pinLight", "orbit": "fast"})").issues) == "visuals[0].parts[0].orbit");
    CHECK(FatalField(ReadParts(R"({"trail": "pinLight", "spread": 5})").issues) == "visuals[0].parts[0].spread");
}

TEST_CASE("SkillVisuals.json: particles can start at the character's bones [data][skills]")
{
    const std::string flames = R"({"particle": "spark", "at": "target", "follow": true, "rate": 25, "atBones": true})";
    const ReadResult result = ReadParts(flames + R"(, {"particle": "spark"})");
    REQUIRE(result.issues.empty());
    CHECK(result.data.visuals.front().parts[0].atBones);
    CHECK_FALSE(result.data.visuals.front().parts[1].atBones);
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(flames) != std::string::npos);
    CHECK(Read(text).data == result.data);

    CHECK(ReadParts(R"({"sprite": "light", "at": "target", "atBones": true})").data.visuals.front().parts[0].atBones);
    CHECK(FatalField(ReadParts(R"({"model": "ring", "atBones": true})").issues) == "visuals[0].parts[0].atBones");
    CHECK(FatalField(ReadParts(R"({"particle": "spark", "atBones": 1})").issues) == "visuals[0].parts[0].atBones");
}

TEST_CASE("SkillVisuals.json: a wrong value is a fatal problem that leaves the visual out [data][skills]")
{
    CHECK(FatalField(ReadParts(R"({"model": "none"})").issues) == "visuals[0].parts[0].model");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "particle": "spark"})").issues) == "visuals[0].parts[0]");
    CHECK(FatalField(ReadParts(R"({"at": "caster"})").issues) == "visuals[0].parts[0]");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "at": "ground"})").issues) == "visuals[0].parts[0].at");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "duration": 0})").issues) == "visuals[0].parts[0].duration");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "delay": -1})").issues) == "visuals[0].parts[0].delay");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "delay": 61})").issues) == "visuals[0].parts[0].delay");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "offset": [1, 2]})").issues) == "visuals[0].parts[0].offset");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "scale": [-1, 1]})").issues) == "visuals[0].parts[0].scale");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "alpha": [1, 0, 1, 0]})").issues) == "visuals[0].parts[0].alpha");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "alpha": [1]})").issues) == "visuals[0].parts[0].alpha");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "velocity": 5})").issues) == "visuals[0].parts[0].velocity");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "glow": 1})").issues) == "visuals[0].parts[0].glow");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "travel": "yes"})").issues) == "visuals[0].parts[0].travel");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "at": "target", "travel": true})").issues) ==
          "visuals[0].parts[0].travel");
    CHECK(FatalField(ReadParts(R"({"particle": "spark", "count": 0})").issues) == "visuals[0].parts[0].count");
    CHECK(FatalField(ReadParts(R"({"particle": "spark", "subType": 1.5})").issues) == "visuals[0].parts[0].subType");
    CHECK(ReadParts(R"({"model": "none"})").data.visuals.empty());
    CHECK(FatalField(Read(R"({"formatVersion": 1, "visuals": [{"name": "v", "parts": []}]})").issues) ==
          "visuals[0].parts");
}

TEST_CASE("SkillVisuals.json: names are unique, models are .bmd files and paths use / [data][skills]")
{
    CHECK(FatalField(Read(R"({"formatVersion": 1, "models": [{"name": "a", "file": "Effect/A.bmd"},
                                                            {"name": "a", "file": "Effect/B.bmd"}], "visuals": []})")
                         .issues) == "models[1].name");
    CHECK(FatalField(Read(R"({"formatVersion": 1, "models": [{"name": "a", "file": "Effect/A.jpg"}], "visuals": []})")
                         .issues) == "models[0].file");
    CHECK(FatalField(Read(R"({"formatVersion": 1, "textures": [{"name": "a", "file": "Effect\\A.jpg"}], "visuals": []})")
                         .issues) == "textures[0].file");
    CHECK(FatalField(Read(R"({"formatVersion": 1, "visuals": [{"name": "v", "parts": [{"particle": "spark"}]},
                                                             {"name": "v", "parts": [{"particle": "spark"}]}]})")
                         .issues) == "visuals[1].name");
    CHECK(FatalField(Read(R"({"formatVersion": 1})").issues) == "visuals");
    CHECK(HasWarning(ReadParts(R"({"model": "ring", "size": 2})").issues));
}

TEST_CASE("SkillVisuals.json: sprites, particles and trails name types of the effect catalogue [data][skills]")
{
    const ReadResult result = Read(R"({"formatVersion": 1, "textures": [{"name": "ring", "file": "Effect/Ring.jpg"}],
        "visuals": [{"name": "v", "parts": [{"sprite": "ring"}, {"sprite": "flare"}, {"particle": "spark"},
                                            {"sprite": "nothing"}, {"particle": "flare"}, {"trail": "pinLight"},
                                            {"trail": "spark"}, {"effect": "stone"}, {"effect": "spark"}]}]})");
    REQUIRE(result.issues.empty());
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateSkillVisualEffectTypes(
        result.data, {IsSpriteType, IsParticleType, IsJointType, IsEffectType}, "SkillVisuals.json", issues);
    REQUIRE(issues.size() == 4);
    CHECK(issues[0].field == "visuals[0].parts[3].sprite");
    CHECK(issues[1].field == "visuals[0].parts[4].particle");
    CHECK(issues[2].field == "visuals[0].parts[6].trail");
    CHECK(issues[3].field == "visuals[0].parts[8].effect");
}

TEST_CASE("SkillVisuals.json: a visual's parts can fly at a speed and burst on arrival [data][skills]")
{
    const std::string visual = R"({"name": "v", "speed": 300, "speedUp": 1.2, "parts": [)";
    const std::string flight = R"({"ribbon": "floor", "travel": true, "goalHeight": 100, "bend": [50, 0, 40], )"
                               R"("scale": 30, "scroll": -2, "tail": 0.2, "repeat": 3, "jitter": 15})";
    const std::string burst = R"({"effect": "stone", "at": "target", "onArrival": true, "firstOnly": true})";
    const ReadResult result = Read(R"({"formatVersion": 1, "textures": [{"name": "floor", "file": "Effect/Floor.jpg"}],
        "visuals": [)" + visual + flight + ", " + burst + "]}]}");
    REQUIRE(result.issues.empty());
    const Data::Skills::SkillVisual& read = result.data.visuals.front();
    CHECK(read.speed == doctest::Approx(300));
    CHECK(read.speedUp == doctest::Approx(1.2));
    CHECK(read.parts[0].kind == VisualPartKind::Ribbon);
    CHECK(read.parts[0].goalHeight.value_or(0) == doctest::Approx(100));
    CHECK(read.parts[0].tail == doctest::Approx(0.2));
    CHECK(read.parts[0].repeat == doctest::Approx(3));
    CHECK(read.parts[0].jitter == doctest::Approx(15));
    CHECK(read.parts[1].kind == VisualPartKind::Effect);
    CHECK(read.parts[1].onArrival);
    CHECK(read.parts[1].firstOnly);
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(flight) != std::string::npos);
    CHECK(text.find(burst) != std::string::npos);
    CHECK(Read(text).data == result.data);
}

TEST_CASE("SkillVisuals.json: a hit can start at the source the cast left [data][skills]")
{
    const std::string source = R"({"model": "ring", "source": true, "velocity": [0, 50, 0], "speedUp": 1.1, )"
                               R"("orbit": 90, "center": [0, 100, 0], "glow": true, )"
                               R"("meshColors": [[1, 0.2, 0.6], [0, 0, 0]], "scroll": 0.5})";
    const std::string ray = R"({"ribbon": "floor", "at": "source"})";
    const ReadResult result = ReadParts(source + ", " + ray);
    REQUIRE(result.issues.empty());
    const std::vector<VisualPart>& parts = result.data.visuals.front().parts;
    CHECK(parts[0].source);
    CHECK(parts[0].speedUp == doctest::Approx(1.1));
    CHECK(parts[0].center == std::array<double, 3>{0, 100, 0});
    REQUIRE(parts[0].meshColors.size() == 2);
    CHECK(parts[0].meshColors[0][1] == doctest::Approx(0.2));
    CHECK(parts[1].anchor == VisualAnchor::Source);
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(source) != std::string::npos);
    CHECK(text.find(ray) != std::string::npos);
    CHECK(Read(text).data == result.data);
}

TEST_CASE("SkillVisuals.json: the fields of flights, ribbons and meshes only go where they work [data][skills]")
{
    CHECK(FatalField(ReadParts(R"({"model": "ring", "onArrival": true})").issues) == "visuals[0].parts[0].onArrival");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "speedUp": 0})").issues) == "visuals[0].parts[0].speedUp");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "speedUp": 2.5})").issues) == "visuals[0].parts[0].speedUp");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "tail": 1})").issues) == "visuals[0].parts[0].tail");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "meshColors": [[1, 1, 1]]})").issues) ==
          "visuals[0].parts[0].meshColors");
    CHECK(FatalField(ReadParts(R"({"model": "ring", "glow": true, "meshColors": [[1, 1]]})").issues) ==
          "visuals[0].parts[0].meshColors");
    CHECK(FatalField(ReadParts(R"({"ribbon": "ring"})").issues) == "visuals[0].parts[0].ribbon");
}

TEST_CASE("SkillVisuals.json: a part can darken, stand at a bone, pulse and whirl [data][skills]")
{
    const std::string model = R"({"model": "ring", "bone": 42, "swirl": 750, "pulses": 3, "color": [0, 1, 1], )"
                              R"("subtract": true, "meshColors": [[0, 1, 1]], "jitter": 50})";
    const std::string ribbon = R"({"ribbon": "floor", "travel": true, "goalBone": 42, "subtract": true, "tail": 0.4, )"
                               R"("cross": true})";
    const std::string sprite = R"({"sprite": "flare", "at": "target", "bone": "random"})";
    const ReadResult result = ReadParts(model + ", " + ribbon + ", " + sprite);
    REQUIRE(result.issues.empty());
    const std::vector<VisualPart>& parts = result.data.visuals.front().parts;
    REQUIRE(parts.size() == 3);
    CHECK(parts[0].subtract);
    CHECK(parts[0].bone == 42);
    CHECK(parts[0].swirl == doctest::Approx(750));
    CHECK(parts[0].pulses == 3);
    CHECK(parts[1].goalBone == 42);
    CHECK(parts[1].cross);
    CHECK(parts[2].bone == Data::Skills::AnyBone);
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(model) != std::string::npos);
    CHECK(text.find(ribbon) != std::string::npos);
    CHECK(text.find(sprite) != std::string::npos);
    CHECK(Read(text).data == result.data);
}

TEST_CASE("SkillVisuals.json: darkening, bones and pulses only go where they work [data][skills]")
{
    const auto fieldOf = [](const std::string& part) { return FatalField(ReadParts(part).issues); };
    CHECK(fieldOf(R"({"model": "ring", "glow": true, "subtract": true})") == "visuals[0].parts[0].subtract");
    CHECK(fieldOf(R"({"particle": "spark", "subtract": true})") == "visuals[0].parts[0].subtract");
    CHECK(fieldOf(R"({"model": "ring", "bone": 200})") == "visuals[0].parts[0].bone");
    CHECK(fieldOf(R"({"model": "ring", "bone": "hand"})") == "visuals[0].parts[0].bone");
    CHECK(fieldOf(R"({"model": "ring", "goalBone": "random"})") == "visuals[0].parts[0].goalBone");
    CHECK(fieldOf(R"({"model": "ring", "pulses": -1})") == "visuals[0].parts[0].pulses");
    CHECK(fieldOf(R"({"model": "ring", "cross": true})") == "visuals[0].parts[0].cross");
    CHECK(fieldOf(R"({"sprite": "flare", "jitter": 5})") == "visuals[0].parts[0].jitter");
}

TEST_CASE("SkillVisuals.json: a texture can be a sheet of pictures, a model can point along the arm [data][skills]")
{
    const std::string model = R"({"model": "ring", "bone": 42, "pointsTo": 36, "follow": true, "glow": true, )"
                              R"("pictures": [4, 15, 12.5]})";
    const ReadResult result = ReadParts(model + R"(, {"ribbon": "floor", "tail": 0.4, "repeat": -1})");
    REQUIRE(result.issues.empty());
    const std::vector<VisualPart>& parts = result.data.visuals.front().parts;
    CHECK(parts[0].pointsTo == 36);
    CHECK(parts[0].pictures == Data::Skills::VisualPictures{4, 15, 12.5});
    CHECK(parts[1].repeat == doctest::Approx(-1));
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(model) != std::string::npos);
    CHECK(Read(text).data == result.data);

    const auto fieldOf = [](const std::string& part) { return FatalField(ReadParts(part).issues); };
    CHECK(fieldOf(R"({"sprite": "flare", "pictures": [4, 17, 25]})") == "visuals[0].parts[0].pictures");
    CHECK(fieldOf(R"({"sprite": "flare", "pictures": 4})") == "visuals[0].parts[0].pictures");
    CHECK(fieldOf(R"({"model": "ring", "pictures": [4, 16, 25]})") == "visuals[0].parts[0].pictures");
    CHECK(fieldOf(R"({"model": "ring", "pointsTo": 36})") == "visuals[0].parts[0].pointsTo");
}

TEST_CASE("SkillVisuals.json: a weapon shows again at a bone [data][skills]")
{
    const std::string weapon = R"({"weapon": "floor", "bone": 42, "follow": true, "color": [0.6, 0.6, 0.6], )"
                               R"("scroll": 1})";
    const ReadResult result = ReadParts(weapon + R"(, {"sprite": "flare", "onWeapon": 0.5})");
    REQUIRE(result.issues.empty());
    CHECK(result.data.visuals.front().parts[0].kind == VisualPartKind::Weapon);
    CHECK(result.data.visuals.front().parts[1].onWeapon == doctest::Approx(0.5));
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(weapon) != std::string::npos);
    CHECK(Read(text).data == result.data);

    const auto fieldOf = [](const std::string& part) { return FatalField(ReadParts(part).issues); };
    CHECK(fieldOf(R"({"sprite": "flare", "onWeapon": 1.5})") == "visuals[0].parts[0].onWeapon");
    CHECK(fieldOf(R"({"ribbon": "floor", "onWeapon": 0.5})") == "visuals[0].parts[0].onWeapon");
    CHECK(fieldOf(R"({"weapon": "floor"})") == "visuals[0].parts[0].bone");
    CHECK(fieldOf(R"({"weapon": "floor", "bone": "random"})") == "visuals[0].parts[0].bone");
    CHECK(fieldOf(R"({"weapon": "ring", "bone": 42})") == "visuals[0].parts[0].weapon");
}

TEST_CASE("SkillVisuals.json: a visual can show for as long as a buff lasts [data][skills]")
{
    const std::string head = R"({"formatVersion": 1, "visuals": [{"name": "v", "whileBuff": )";
    const ReadResult result = Read(head + R"(174, "parts": [{"sprite": "flare", "follow": true}]}]})");
    REQUIRE(result.issues.empty());
    CHECK(result.data.visuals.front().whileBuff == 174);
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(R"("whileBuff": 174)") != std::string::npos);
    CHECK(Read(text).data == result.data);
    CHECK(FatalField(Read(head + R"(0, "parts": [{"sprite": "flare"}]}]})").issues) == "visuals[0].whileBuff");
    CHECK(FatalField(Read(head + R"(174, "parts": [{"effect": "stone"}]}]})").issues) == "visuals[0].parts[0]");
}

TEST_CASE("SkillVisuals.json: a visual can show on a monster as long as it lives [data][skills]")
{
    const std::string head = R"({"formatVersion": 1, "visuals": [{"name": "v", "whileMonster": )";
    const ReadResult result = Read(head + R"(918, "parts": [{"sprite": "flare", "follow": true}]}]})");
    REQUIRE(result.issues.empty());
    CHECK(result.data.visuals.front().whileMonster == 918);
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(R"("whileMonster": 918)") != std::string::npos);
    CHECK(Read(text).data == result.data);
    CHECK(FatalField(Read(head + R"(1024, "parts": [{"sprite": "flare"}]}]})").issues) == "visuals[0].whileMonster");
    CHECK(FatalField(Read(head + R"(918, "whileBuff": 174, "parts": [{"sprite": "flare"}]}]})").issues) ==
          "visuals[0].whileMonster");
    CHECK(FatalField(Read(head + R"(918, "parts": [{"effect": "stone"}]}]})").issues) == "visuals[0].parts[0]");
}

TEST_CASE("SkillVisuals.json: a part that travels can go to the caster [data][skills]")
{
    const std::string part = R"({"sprite": "flare", "travel": true, "toCaster": true, "offset": [100, 0, 0]})";
    const ReadResult result = ReadParts(part);
    REQUIRE(result.issues.empty());
    CHECK(result.data.visuals.front().parts.front().toCaster);
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(part) != std::string::npos);
    CHECK(Read(text).data == result.data);
    CHECK(FatalField(ReadParts(R"({"sprite": "flare", "toCaster": true})").issues) == "visuals[0].parts[0].toCaster");
}

TEST_CASE("SkillVisuals.json: a part can move on its own and go through a middle value [data][skills]")
{
    const std::string part = R"({"model": "ring", "offset": [0, 10, 0], "velocity": [0, 1250, 0], )"
                             R"("scale": [1, 2], "alpha": [0.2, 0.5, 0.2]})";
    const ReadResult result = ReadParts(part);
    REQUIRE(result.issues.empty());
    const VisualPart& read = result.data.visuals.front().parts.front();
    CHECK(read.velocity == std::array<double, 3>{0, 1250, 0});
    CHECK_FALSE(read.scale.middle.has_value());
    CHECK(read.alpha.from == doctest::Approx(0.2));
    CHECK(read.alpha.middle.value_or(0) == doctest::Approx(0.5));
    CHECK(read.alpha.to == doctest::Approx(0.2));
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(part) != std::string::npos);
    CHECK(Read(text).data == result.data);
}

TEST_CASE("SkillVisuals.json: a visual's delays can shorten with the attack speed [data][skills]")
{
    const std::string head = R"({"formatVersion": 1, "visuals": [{"name": "v", )";
    const std::string parts = R"("parts": [{"sprite": "flare"}]}]})";
    const ReadResult result = Read(head + R"("attackSpeedUp": 0.0125, )" + parts);
    REQUIRE(result.issues.empty());
    CHECK(result.data.visuals.front().attackSpeedUp == doctest::Approx(0.0125));
    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(R"("attackSpeedUp": 0.0125)") != std::string::npos);
    CHECK(Read(text).data == result.data);
    CHECK(Data::Skills::WriteSkillVisualsJson(Read(head + parts).data).find("attackSpeedUp") == std::string::npos);
    CHECK(FatalField(Read(head + R"("attackSpeedUp": -1, )" + parts).issues) == "visuals[0].attackSpeedUp");
}

TEST_CASE("SkillVisuals.json: a hit visual can wait for each target and start at the one before [data][skills]")
{
    const std::string head = R"({"formatVersion": 1, "visuals": [{"name": "v", )";
    const ReadResult result = Read(head + R"("hitDelay": 0.12, "parts": [
        {"sprite": "flare", "at": "previous", "travel": true}, {"sprite": "flare", "at": "target"}]}]})");
    REQUIRE(result.issues.empty());
    REQUIRE(result.data.visuals.size() == 1);
    CHECK(result.data.visuals.front().hitDelay == doctest::Approx(0.12));
    CHECK(result.data.visuals.front().parts[0].anchor == VisualAnchor::Previous);
    CHECK(result.data.visuals.front().parts[0].travel);

    const std::string text = Data::Skills::WriteSkillVisualsJson(result.data);
    CHECK(text.find(R"("hitDelay": 0.12)") != std::string::npos);
    CHECK(text.find(R"({"sprite": "flare", "at": "previous", "travel": true})") != std::string::npos);
    CHECK(Read(text).data == result.data);

    const ReadResult none = ReadParts(R"({"sprite": "flare"})");
    CHECK(none.data.visuals.front().hitDelay == 0.0);
    CHECK(Data::Skills::WriteSkillVisualsJson(none.data).find("hitDelay") == std::string::npos);

    CHECK(FatalField(Read(head + R"("hitDelay": -1, "parts": [{"sprite": "flare"}]}]})").issues) ==
          "visuals[0].hitDelay");
}

TEST_CASE("SkillVisuals.json: a skill's castVisual and hitVisual name visuals of the file [data][skills]")
{
    const ReadResult result = ReadParts(R"({"particle": "spark"})");
    std::vector<Data::Skills::SkillDefinition> skills(3);
    skills[0].castVisual = "v";
    skills[0].hitVisual = "v";
    skills[1].castVisual = "missing";
    skills[2].hitVisual = "missing";
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateSkillVisualNames(skills, result.data, "Skills.json", issues);
    REQUIRE(issues.size() == 2);
    CHECK(issues[0].severity == ItemDataIssueSeverity::Fatal);
    CHECK(issues[0].field == "skills[1].castVisual");
    CHECK(issues[1].severity == ItemDataIssueSeverity::Fatal);
    CHECK(issues[1].field == "skills[2].hitVisual");
    CHECK(Data::Skills::FindSkillVisual(result.data, "v") != nullptr);
    CHECK(Data::Skills::FindSkillVisual(result.data, "missing") == nullptr);
}

TEST_CASE("SkillVisuals.json: the shipped file reads without problems and saves as it is [data][skills]")
{
    const std::filesystem::path data(MU_TEST_DATA_DIR);
    const std::optional<std::string> text = Data::ReadTextFile(data / "Skills" / "SkillVisuals.json");
    REQUIRE(text.has_value());
    const ReadResult result = Read(*text);
    for (const ItemDataIssue& issue : result.issues)
    {
        CHECK_MESSAGE(false, issue.ToString());
    }
    CHECK_FALSE(result.data.visuals.empty());
    CHECK(Data::Skills::WriteSkillVisualsJson(result.data) == *text);

    const Data::Effects::EffectTypesLoadResult types = Data::Effects::LoadEffectTypeFiles(data / "Effects");
    const auto named = [&types](Data::Effects::EffectKind kind)
    {
        return [&types, kind](std::string_view name)
        {
            const auto& entries = types.types[Data::Effects::ToIndex(kind)];
            return std::ranges::find(entries, name, &Data::Effects::EffectTypeEntry::name) != entries.end();
        };
    };
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateSkillVisualEffectTypes(
        result.data,
        {named(Data::Effects::EffectKind::Sprite), named(Data::Effects::EffectKind::Particle),
         named(Data::Effects::EffectKind::Joint), named(Data::Effects::EffectKind::Effect)},
        "SkillVisuals.json", issues);
    for (const ItemDataIssue& issue : issues)
    {
        CHECK_MESSAGE(false, issue.ToString());
    }
}
