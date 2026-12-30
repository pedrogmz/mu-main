#include "stdafx.h"

#include "doctest.h"

#include "ClientDataScope.h"
#include "SkillTableScope.h"

#include "Data/DataHandler/SkillData/MasterSkillStorage.h"
#include "Data/GameData/SkillData/MasterSkillsJson.h"
#include "Data/DataHandler/SkillData/SkillStorage.h"
#include "Data/DataHandler/TextFile.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Data/GameData/SkillData/SkillNumber.h"
#include "Data/GameData/SkillData/SkillsJson.h"
#include "Data/GameData/SkillData/SkillReferences.h"
#include "Data/DataHandler/BuffData/BuffStorage.h"
#include "Data/DataHandler/ItemData/ItemDataHandler.h"
#include "Data/GameData/ItemData/ItemDatabase.h"
#include "Data/GameData/ItemData/ItemJsonFormat.h"

#include <algorithm>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace
{
using Data::Items::ItemDataIssue;
using Data::Items::ItemDataIssueSeverity;
using Data::Skills::SkillDefinition;

const std::filesystem::path ClientDirectory = std::filesystem::path(MU_TEST_DATA_DIR).parent_path();

struct ReadResult
{
    std::vector<SkillDefinition> skills;
    std::vector<ItemDataIssue> issues;
};

ReadResult Read(const std::string& entries)
{
    ReadResult result;
    const std::string text = R"({"formatVersion": 1, "skills": [)" + entries + "]}";
    std::vector<size_t> fileEntries;
    Data::Skills::ReadSkillsJson(text, "Skills.json", result.skills, result.issues, &fileEntries);
    Data::Skills::ValidateSkills(result.skills, fileEntries, "Skills.json", result.issues);
    return result;
}

// The field of the first fatal problem, or "" for none.
std::string FatalField(const ReadResult& result)
{
    const auto fatal = std::find_if(result.issues.begin(), result.issues.end(), [](const ItemDataIssue& issue)
                                    { return issue.severity == ItemDataIssueSeverity::Fatal; });
    return fatal != result.issues.end() ? fatal->field : "";
}
} // namespace

TEST_CASE("Skills.json: the shipped file loads without problems and saves as it is")
{
    ClientDataScope client(ClientDirectory);
    const Data::Skills::SkillsLoadResult loaded = Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile());
    // Only the warning that one Spanish name is longer than the table keeps.
    for (const ItemDataIssue& issue : loaded.issues)
    {
        CHECK_MESSAGE(issue.severity == ItemDataIssueSeverity::Warning, issue.ToString());
    }
    REQUIRE(loaded.skills.size() == 436);
    CHECK(std::is_sorted(loaded.skills.begin(), loaded.skills.end(),
                         [](const SkillDefinition& a, const SkillDefinition& b) { return a.number < b.number; }));

    const std::optional<std::string> text = Data::ReadTextFile(Data::Skills::GetSkillsFile());
    REQUIRE(text.has_value());
    CHECK(Data::Skills::WriteSkillsJson(loaded.skills) == *text);
}

TEST_CASE("Skills.json: the table has a row up to the highest number and the editor's rows save as they load")
{
    ClientDataScope client(ClientDirectory);
    SkillTableScope table(0);
    const Data::Skills::SkillsLoadResult loaded = Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile());
    g_SkillDatabase.Build(loaded.skills, "pt");

    CHECK(g_SkillDatabase.Count() == loaded.skills.back().number + 1);
    CHECK(std::wstring(g_SkillDatabase.Get(1).Name) == L"Veneno");
    g_SkillDatabase.SetDisplayLocale("en");
    CHECK(std::wstring(g_SkillDatabase.Get(1).Name) == L"Poison");

    const std::optional<std::string> text = Data::ReadTextFile(Data::Skills::GetSkillsFile());
    REQUIRE(text.has_value());
    CHECK(Data::Skills::WriteSkillsJson(g_SkillDatabase.GetDefinitions()) == *text);
    // A Spanish name is longer than the row holds; the row keeps it cut, the file whole.
    g_SkillDatabase.SetDisplayLocale("es");
    CHECK(Data::Skills::WriteSkillsJson(g_SkillDatabase.GetDefinitions()) == *text);
    g_SkillDatabase.SetDisplayLocale("en");

    // A name the editor changes goes to the display language's text only.
    std::wcscpy(table[1].Name, L"Gift");
    const std::vector<SkillDefinition> changed = g_SkillDatabase.GetDefinitions();
    CHECK(changed.front().displayName.GetNeutral() == "Gift");
    CHECK(changed.front().displayName.GetOwn("pt") == "Veneno");
}

TEST_CASE("Skills.json: every shipped master skill and the skill it builds on are skills of the table")
{
    ClientDataScope client(ClientDirectory);
    SkillTableScope table(0);
    g_SkillDatabase.Build(Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile()).skills, "en");
    const Data::Skills::MasterSkillsLoadResult masters =
        Data::Skills::LoadMasterSkillsFile(Data::Skills::GetMasterSkillsFile());
    REQUIRE_FALSE(masters.skills.empty());
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateMasterSkillNumbers(
        masters.skills, [](int skill) { return g_SkillDatabase.Has(skill); }, "MasterSkills.json", issues);
    // Nova Cast Strengthener (395) builds on 58, Nova's charge, which a character learns as Nova (40).
    CHECK_MESSAGE(issues.empty(), (issues.empty() ? std::string() : issues.front().message));
}

TEST_CASE("Skills.json: a master skill which builds on Nova's charge waits for Nova")
{
    CHECK(Data::Skills::GetLearnedSkill(AT_SKILL_NOVA_BEGIN) == AT_SKILL_NOVA);
    CHECK(Data::Skills::GetLearnedSkill(AT_SKILL_NOVA) == AT_SKILL_NOVA);
    Data::Skills::MasterSkillDefinition cast;
    cast.skill = 395;
    cast.brand = AT_SKILL_NOVA_BEGIN;
    const std::vector<Data::Skills::MasterSkillDefinition> skills{cast};
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateMasterSkillNumbers(
        skills, [](int skill) { return skill == 395 || skill == AT_SKILL_NOVA; }, "MasterSkills.json", issues);
    CHECK(issues.empty());
    Data::Skills::ValidateMasterSkillNumbers(
        skills, [](int skill) { return skill == 395; }, "MasterSkills.json", issues);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().message.rfind("58 is no skill", 0) == 0);
}

TEST_CASE("Skills.json: the attack skills of the classes of later seasons name their class and step")
{
    ClientDataScope client(ClientDirectory);
    const Data::Skills::SkillsLoadResult loaded = Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile());
    REQUIRE_FALSE(Data::Items::HasFatal(loaded.issues));

    const std::span<const char* const> classKeys = Data::Items::GetItemClassKeys();
    const auto classIndex = [classKeys](const char* name)
    {
        const auto found = std::find_if(classKeys.begin(), classKeys.end(),
                                        [name](const char* key) { return std::string_view(key) == name; });
        return found == classKeys.end() ? classKeys.size() : static_cast<size_t>(found - classKeys.begin());
    };

    struct Expected
    {
        int number;
        const char* name;
        const char* className;
        BYTE step;
        Data::Skills::SkillCastType castType;
    };
    constexpr Expected expected[] = {
        {240, "Magical Shot", "runeWizard", 1, Data::Skills::SkillCastType::Direct},
        {271, "Spin Step", "growLancer", 1, Data::Skills::SkillCastType::Area},
        {274, "Magic Pin", "growLancer", 1, Data::Skills::SkillCastType::Direct},
        {275, "Clash", "growLancer", 1, Data::Skills::SkillCastType::Direct},
        {276, "Harsh Strike", "growLancer", 1, Data::Skills::SkillCastType::Direct},
        {277, "Shining Peak", "growLancer", 1, Data::Skills::SkillCastType::AreaTarget},
        {279, "Breche", "growLancer", 1, Data::Skills::SkillCastType::Area},
        {283, "Magic Arrow", "runeWizard", 1, Data::Skills::SkillCastType::Direct},
        {284, "Plasma Ball", "runeWizard", 1, Data::Skills::SkillCastType::Area},
        {285, "Lightning Storm", "runeWizard", 3, Data::Skills::SkillCastType::Area},
        {288, "Charge Slash", "illusionKnight", 1, Data::Skills::SkillCastType::Direct},
        {289, "Wind Glaive", "illusionKnight", 1, Data::Skills::SkillCastType::Area},
        {290, "Blade Storm", "illusionKnight", 3, Data::Skills::SkillCastType::Area},
        {293, "Oversting", "growLancer", 3, Data::Skills::SkillCastType::Area},
        {294, "Wild Breath", "growLancer", 3, Data::Skills::SkillCastType::Area},
        {295, "Runic Spear", "runeWizard", 2, Data::Skills::SkillCastType::Area},
        {296, "Rune Phrase", "runeWizard", 3, Data::Skills::SkillCastType::Area},
    };
    for (const Expected& entry : expected)
    {
        const auto found = std::find_if(loaded.skills.begin(), loaded.skills.end(),
                                        [&entry](const SkillDefinition& skill)
                                        { return skill.number == entry.number; });
        REQUIRE_MESSAGE(found != loaded.skills.end(), entry.number);
        CHECK(found->displayName.Get("en") == entry.name);
        const size_t index = classIndex(entry.className);
        REQUIRE(index < classKeys.size());
        CHECK(found->attribute.RequireClass[index] == entry.step);
        CHECK(found->castType == entry.castType);
    }
}

TEST_CASE("Skills.json: a number used twice or an unknown class stops the game, a long name is cut")
{
    const std::string poison = R"({"number": 1, "displayName": {"en": "Poison"}})";
    CHECK(FatalField(Read(poison + "," + poison)) == "skills[1].number");
    // The name is optional, and unique among the skills.
    const ReadResult named = Read(R"({"number": 1, "name": "poison", "displayName": "Poison"})");
    REQUIRE(named.skills.size() == 1);
    CHECK(named.skills.front().name == "poison");
    CHECK(Data::Skills::WriteSkillsJson(named.skills).find(R"("name": "poison")") != std::string::npos);
    CHECK(FatalField(Read(R"({"number": 1, "name": "poison", "displayName": "A"},
                            {"number": 2, "name": "poison", "displayName": "B"})")) == "skills[1].name");
    CHECK(FatalField(Read(R"({"number": 1, "name": "no name", "displayName": "A"})")) == "skills[0].name");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "Poison", "classRequirements": {"wizard": 1}})")) ==
          "skills[0].classRequirements.wizard");
    // A long name is cut, as the buff names are.
    const ReadResult longName =
        Read(R"({"number": 1, "displayName": {"en": "Poison", "pt": ")" + std::string(50, 'a') + R"("}})");
    CHECK(FatalField(longName).empty());
    REQUIRE(longName.issues.size() == 1);
    CHECK(longName.issues.front().field == "skills[0].displayName.pt");
    CHECK(Read(R"({"number": 1, "displayName": {"en": ")" + std::string(49, 'a') + R"("}})").issues.empty());
    CHECK(FatalField(Read(R"({"number": 1, "displayName": {"pt": "Veneno"}})")) == "skills[0].displayName");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "Poison", "requirements": {"level": 70000}})")) ==
          "skills[0].requirements.level");
    // The energy is a requirement of a skill without a level and a factor of one with a level, never both.
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "requirements": {"level": 10, "energy": 5}})")) ==
          "skills[0].requirements.energy");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "energyPerLevel": 5})")) == "skills[0].energyPerLevel");
    const ReadResult factor = Read(
        R"({"number": 1, "displayName": "A", "requirements": {"level": 10, "leadership": 3}, "energyPerLevel": 5})");
    REQUIRE(factor.skills.size() == 1);
    CHECK(factor.skills.front().attribute.Energy == 5);
    CHECK(factor.skills.front().attribute.Charisma == 3);
    CHECK(FatalField(Read(R"({"number": 65536, "displayName": "Poison"})")) == "skills[0].number");
}

TEST_CASE("Skills.json: an icon names an atlas and a cell in it")
{
    const ReadResult read =
        Read(R"({"number": 700, "displayName": "Test", "icon": {"atlas": "master", "column": 24, "row": 17}})");
    REQUIRE(read.skills.size() == 1);
    const SKILL_ATTRIBUTE& skill = read.skills.front().attribute;
    CHECK(skill.IconAtlas == SkillIconAtlas::Master);
    CHECK(skill.IconColumn == 24);
    CHECK(skill.IconRow == 17);
    CHECK(Data::Skills::WriteSkillsJson(read.skills).find(R"("icon": {)") != std::string::npos);

    CHECK(
        FatalField(Read(R"({"number": 1, "displayName": "A", "icon": {"atlas": "skill1", "column": 12, "row": 0}})")) ==
        "skills[0].icon.column");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "icon": {"atlas": "items", "column": 0, "row": 0}})")) ==
          "skills[0].icon.atlas");
}

TEST_CASE("Skills.json: aimsAtTile belongs to an area skill and is left out when false")
{
    const ReadResult aimed = Read(R"({"number": 1, "displayName": "A", "castType": "area", "aimsAtTile": true})");
    REQUIRE(aimed.skills.size() == 1);
    CHECK(aimed.skills.front().aimsAtTile);
    CHECK(Data::Skills::WriteSkillsJson(aimed.skills).find(R"("aimsAtTile": true)") != std::string::npos);

    const ReadResult atCaster = Read(R"({"number": 1, "displayName": "A", "castType": "area"})");
    REQUIRE(atCaster.skills.size() == 1);
    CHECK_FALSE(atCaster.skills.front().aimsAtTile);
    CHECK(Data::Skills::WriteSkillsJson(atCaster.skills).find("aimsAtTile") == std::string::npos);

    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "aimsAtTile": true})")) == "skills[0].aimsAtTile");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "castType": "area", "aimsAtTile": 1})")) ==
          "skills[0].aimsAtTile");
}

TEST_CASE("Skills.json: castType names the server's skill type and is left out for a direct hit")
{
    const ReadResult area = Read(R"({"number": 1, "displayName": "A", "castType": "area"})");
    REQUIRE(area.skills.size() == 1);
    CHECK(area.skills.front().castType == Data::Skills::SkillCastType::Area);
    CHECK(Data::Skills::WriteSkillsJson(area.skills).find(R"("castType": "area")") != std::string::npos);

    const ReadResult direct = Read(R"({"number": 1, "displayName": "A"})");
    REQUIRE(direct.skills.size() == 1);
    CHECK(direct.skills.front().castType == Data::Skills::SkillCastType::Direct);
    CHECK(Data::Skills::WriteSkillsJson(direct.skills).find("castType") == std::string::npos);

    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "castType": "cone"})")) == "skills[0].castType");
    ReadResult unnamed = Read(R"({"number": 1, "displayName": "A"})");
    REQUIRE(unnamed.skills.size() == 1);
    unnamed.skills.front().castType = static_cast<Data::Skills::SkillCastType>(1);
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateSkills(unnamed.skills, {}, "Skills.json", issues);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().field == "skills[0].castType");
    CHECK(issues.front().severity == ItemDataIssueSeverity::Fatal);
}

TEST_CASE("Skills.json: castVisual names a visual by its name and is left out for none")
{
    const ReadResult shown = Read(R"({"number": 1, "displayName": "A", "castVisual": "glWrath"})");
    REQUIRE(shown.skills.size() == 1);
    CHECK(shown.skills.front().castVisual == "glWrath");
    CHECK(Data::Skills::WriteSkillsJson(shown.skills).find(R"("castVisual": "glWrath")") != std::string::npos);

    const ReadResult none = Read(R"({"number": 1, "displayName": "A"})");
    REQUIRE(none.skills.size() == 1);
    CHECK(none.skills.front().castVisual.empty());
    CHECK(Data::Skills::WriteSkillsJson(none.skills).find("castVisual") == std::string::npos);

    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "castVisual": 3})")) == "skills[0].castVisual");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "castVisual": "a b"})")) == "skills[0].castVisual");
}

TEST_CASE("Skills.json: hitVisual names a visual by its name and is left out for none")
{
    const ReadResult shown = Read(R"({"number": 1, "displayName": "A", "castVisual": "a", "hitVisual": "b"})");
    REQUIRE(shown.skills.size() == 1);
    CHECK(shown.skills.front().castVisual == "a");
    CHECK(shown.skills.front().hitVisual == "b");
    CHECK(Data::Skills::WriteSkillsJson(shown.skills).find(R"("hitVisual": "b")") != std::string::npos);

    const ReadResult none = Read(R"({"number": 1, "displayName": "A"})");
    REQUIRE(none.skills.size() == 1);
    CHECK(none.skills.front().hitVisual.empty());
    CHECK(Data::Skills::WriteSkillsJson(none.skills).find("hitVisual") == std::string::npos);

    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "hitVisual": 3})")) == "skills[0].hitVisual");
}

TEST_CASE("Skills.json: castSound names a sound by its SOUND_ id and is left out for none")
{
    const ReadResult sound = Read(R"({"number": 1, "displayName": "A", "castSound": "SOUND_GROWLANCER_WRATH"})");
    REQUIRE(sound.skills.size() == 1);
    CHECK(sound.skills.front().castSound == "SOUND_GROWLANCER_WRATH");
    CHECK(Data::Skills::WriteSkillsJson(sound.skills).find(R"("castSound": "SOUND_GROWLANCER_WRATH")") !=
          std::string::npos);

    const ReadResult silent = Read(R"({"number": 1, "displayName": "A"})");
    REQUIRE(silent.skills.size() == 1);
    CHECK(silent.skills.front().castSound.empty());
    CHECK(Data::Skills::WriteSkillsJson(silent.skills).find("castSound") == std::string::npos);

    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "castSound": "SOUND_NONE_AT_ALL"})")) ==
          "skills[0].castSound");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "castSound": 3})")) == "skills[0].castSound");
    ReadResult unknown = Read(R"({"number": 1, "displayName": "A"})");
    REQUIRE(unknown.skills.size() == 1);
    unknown.skills.front().castSound = "SOUND_NONE_AT_ALL";
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateSkills(unknown.skills, {}, "Skills.json", issues);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().field == "skills[0].castSound");
    CHECK(issues.front().severity == ItemDataIssueSeverity::Fatal);
}

TEST_CASE("Skills.json: the skill table finds the cast sound of a skill and lists each sound once")
{
    const ReadResult read = Read(R"({"number": 1, "displayName": "A", "castSound": "SOUND_GROWLANCER_WRATH"},
                                    {"number": 2, "displayName": "B", "castSound": "SOUND_GROWLANCER_WRATH"},
                                    {"number": 3, "displayName": "C"})");
    REQUIRE(read.skills.size() == 3);
    SkillTableScope table(0);
    g_SkillDatabase.Build(read.skills, "en");
    CHECK(g_SkillDatabase.CastSound(1) == SOUND_GROWLANCER_WRATH);
    CHECK(g_SkillDatabase.CastSound(2) == SOUND_GROWLANCER_WRATH);
    CHECK_FALSE(g_SkillDatabase.CastSound(3).has_value());
    CHECK_FALSE(g_SkillDatabase.CastSound(4).has_value());
    CHECK(g_SkillDatabase.CastSounds() == std::vector<ESound>{SOUND_GROWLANCER_WRATH});
    const std::vector<SkillDefinition> saved = g_SkillDatabase.GetDefinitions();
    REQUIRE(saved.size() == 3);
    CHECK(saved[0].castSound == "SOUND_GROWLANCER_WRATH");
    CHECK(saved[2].castSound.empty());
}

TEST_CASE("MasterSkills.json: the shipped file loads without problems and saves as it is")
{
    ClientDataScope client(ClientDirectory);
    const Data::Skills::MasterSkillsLoadResult loaded =
        Data::Skills::LoadMasterSkillsFile(Data::Skills::GetMasterSkillsFile());
    for (const ItemDataIssue& issue : loaded.issues)
    {
        CHECK_MESSAGE(false, issue.ToString());
    }
    const std::optional<std::string> text = Data::ReadTextFile(Data::Skills::GetMasterSkillsFile());
    REQUIRE(text.has_value());
    CHECK(Data::Skills::WriteMasterSkillsJson(loaded.skills) == *text);
}

TEST_CASE("Skills.json: every skill the shipped items and buffs name is a skill of the table")
{
    ClientDataScope client(ClientDirectory);
    SkillTableScope table(0);
    g_SkillDatabase.Build(Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile()).skills, "en");
    std::string error;
    REQUIRE(g_ItemDataHandler.Load(error));
    const Data::Buffs::BuffsLoadResult buffs = Data::Buffs::LoadBuffsFile(Data::Buffs::GetBuffsFile());
    const Data::Skills::SkillExists isSkill = [](int skill) { return g_SkillDatabase.Has(skill); };
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateItemSkills(g_ItemDatabase.GetAllSlots(), isSkill, issues);
    Data::Skills::ValidateBuffCancelSkills(buffs.buffs, isSkill, "Buffs.json", issues);
    for (const ItemDataIssue& issue : issues)
    {
        CHECK_MESSAGE(false, issue.ToString());
    }
}

TEST_CASE("Skills.json: a type, use type or element without a name in the file is refused")
{
    ReadResult read = Read(R"({"number": 1, "displayName": "Poison", "masteryType": "poison"})");
    REQUIRE(read.skills.size() == 1);
    read.skills.front().attribute.MasteryType = 7;
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateSkills(read.skills, {}, "Skills.json", issues);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().field == "skills[0].masteryType");
    CHECK(issues.front().severity == ItemDataIssueSeverity::Fatal);
}

TEST_CASE("Skills.json: a damage type is one of OpenMU's names and saves as it loads")
{
    const ReadResult read = Read(R"({"number": 237, "displayName": "Gigantic Storm", "damageType": "wizardry"})");
    REQUIRE(read.skills.size() == 1);
    CHECK(read.skills.front().attribute.DamageType == static_cast<BYTE>(SkillDamageType::Wizardry));
    CHECK(Data::Skills::WriteSkillsJson(read.skills).find(R"("damageType": "wizardry")") != std::string::npos);

    // Left out, or "none", is no damage type, and isn't written.
    const ReadResult none = Read(R"({"number": 1, "displayName": "A"}, {"number": 2, "displayName": "B",
                                    "damageType": "none"})");
    REQUIRE(none.skills.size() == 2);
    for (const SkillDefinition& skill : none.skills)
    {
        CHECK(skill.attribute.DamageType == static_cast<BYTE>(SkillDamageType::None));
    }
    CHECK(Data::Skills::WriteSkillsJson(none.skills).find("damageType") == std::string::npos);

    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "damageType": "magic"})")) == "skills[0].damageType");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "damageType": 1})")) == "skills[0].damageType");

    ReadResult outOfRange = Read(R"({"number": 1, "displayName": "A"})");
    REQUIRE(outOfRange.skills.size() == 1);
    outOfRange.skills.front().attribute.DamageType = 5;
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateSkills(outOfRange.skills, {}, "Skills.json", issues);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().field == "skills[0].damageType");
}
