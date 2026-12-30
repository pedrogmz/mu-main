#include "stdafx.h"
#include "doctest.h"

#include "I18N/All.h"
#include "UI/Tooltip/ItemTooltipPlacement.h"
#include "UI/Tooltip/ItemTooltipRows.h"

#include <algorithm>
#include <string>

namespace Tooltip = UI::Items::Tooltip;
using Part = ItemTooltipPart;

namespace
{
class EnglishScope
{
public:
    EnglishScope() : m_Previous(I18N::GetCurrentLocale())
    {
        I18N::SetLocale("en");
    }
    ~EnglishScope()
    {
        I18N::SetLocale(m_Previous.c_str());
    }

private:
    std::string m_Previous;
};

std::wstring TextOf(const Tooltip::Row& row)
{
    std::wstring text;
    const bool isNumbered = !row.spans.empty() && row.spans.front().role == "number";
    for (const Tooltip::Span& span : row.spans)
    {
        if (span.role == "value" || (!text.empty() && isNumbered))
            text += L"|";
        if (!text.empty() && (span.role == "fact" || span.role == "need"))
            text += L" ";
        text += span.text;
        if (!span.value.empty())
            text += L" " + span.value;
    }
    std::ranges::replace(text, L'\x00a0', L' ');
    return text;
}

std::vector<std::wstring> TextsOf(const Tooltip::Content& content, bool joinInactive = false)
{
    std::vector<std::wstring> texts;
    for (const Tooltip::Row& row : Tooltip::BuildRows(content, joinInactive))
        texts.push_back(TextOf(row));
    return texts;
}

Tooltip::Row FindRow(const Tooltip::Content& content, const std::wstring& text)
{
    for (const Tooltip::Row& row : Tooltip::BuildRows(content, false))
    {
        if (TextOf(row) == text)
            return row;
    }
    return {};
}
} // namespace

TEST_CASE("the item's own values take a row for each kind [ui][item_tooltip]")
{
    const EnglishScope english;
    Tooltip::Content content;
    content.lines = {{L"\n"},
                     {L"Selling price : 48,250,000", TEXT_COLOR_GREEN, false, Part::Price},
                     {L"\n"},
                     {L"Excellent Dragon Armor +15", TEXT_COLOR_GREEN, true, Part::Name},
                     {L"\n"},
                     {L"Defense: 211", TEXT_COLOR_BLUE, false, Part::Stat},
                     {L"Durability: [162/162]", TEXT_COLOR_WHITE, false, Part::Stat},
                     {L"Minimum Level Requirement: 380", TEXT_COLOR_WHITE, false, Part::RequiredLevel},
                     {L"Strength Requirement: 617", TEXT_COLOR_RED, false, Part::RequiredStrength},
                     {L"(lacking 12)", TEXT_COLOR_RED, false, Part::Missing},
                     {L"Agility Requirement: 236", TEXT_COLOR_WHITE, false, Part::RequiredAgility},
                     {L"Can be equipped by dark knight", TEXT_COLOR_WHITE, false, Part::Class},
                     {L"Can be equipped by Magic Gladiator", TEXT_COLOR_DARKRED, false, Part::Class}};
    content.classes = {{L"dark knight", true}, {L"Magic Gladiator", false}};

    CHECK(TextsOf(content) ==
          std::vector<std::wstring>{
              L"Excellent Dragon Armor +15", L"Selling price 48,250,000", L"Defense 211 Durability 162/162",
              L"Requires level 380, strength 617 (lacking 12) and agility 236", L"Dark knight, Magic Gladiator"});
    CHECK(FindRow(content, L"Dark knight, Magic Gladiator").spans.front().tone == "class");

    content.classes.front().usable = false;
    CHECK(FindRow(content, L"Dark knight, Magic Gladiator").spans.front().tone == "red");
}

TEST_CASE("the options are one section in a fixed order, with their value apart [ui][item_tooltip]")
{
    const EnglishScope english;
    Tooltip::Content content;
    content.lines = {{L"SD auto recovery", TEXT_COLOR_REDPURPLE, true, Part::Guardian},
                     {L"\n"},
                     {L"Max HP Increase +25", TEXT_COLOR_YELLOW, true, Part::Harmony},
                     {L"Increase stamina +10", TEXT_COLOR_BLUE, false, Part::AncientBonus},
                     {L"Luck (success rate of Jewel of Soul +25%)", TEXT_COLOR_BLUE, false, Part::Luck},
                     {L"Luck (critical damage rate +5%)", TEXT_COLOR_BLUE, false, Part::Luck},
                     {L"Additional defense +28", TEXT_COLOR_BLUE, false, Part::Option},
                     {L"Increase Max HP +4%", TEXT_COLOR_BLUE, false, Part::Excellent},
                     {L"Increase Damage +level/20", TEXT_COLOR_BLUE, false, Part::Excellent}};

    CHECK(TextsOf(content) == std::vector<std::wstring>{L"", L"Options", L"SD auto recovery", L"Max HP Increase|+25",
                                                        L"Luck: Jewel of Soul +25%, critical +5%",
                                                        L"Additional defense|+28", L"Increase stamina|+10",
                                                        L"Increase Max HP|+4%", L"Increase Damage|+level/20"});
    CHECK(FindRow(content, L"SD auto recovery").spans.front().tone == "pink");
    CHECK(FindRow(content, L"Max HP Increase|+25").spans.back().tone == "yellow");
}

TEST_CASE("sockets are numbered, the empty ones too, and end with their bonus [ui][item_tooltip]")
{
    const EnglishScope english;
    Tooltip::Content content;
    content.lines = {{L"Socket Item option info", TEXT_COLOR_PURPLE, false, Part::SocketTitle},
                     {L"Socket 1: Water(Defense increase +30)", TEXT_COLOR_BLUE, false, Part::Socket},
                     {L"Socket 2: No item application", TEXT_COLOR_GRAY, false, Part::EmptySocket},
                     {L"Bonus socket option", TEXT_COLOR_PURPLE, false, Part::SocketBonusTitle},
                     {L"Defense increase +24", TEXT_COLOR_BLUE, false, Part::SocketBonus}};
    CHECK(TextsOf(content) == std::vector<std::wstring>{L"", L"Sockets", L"1|Water: Defense increase|+30", L"2|Empty",
                                                        L"Bonus: Defense increase|+24"});
}

TEST_CASE("a rarity shows its grade apart and its text in one piece [ui][item_tooltip]")
{
    const EnglishScope english;
    Tooltip::Content content;
    content.lines = {{L"Rarities", TEXT_COLOR_PURPLE, false, Part::RarityTitle},
                     {L"Phoenix (Legendary)", TEXT_COLOR_ORANGE, false, Part::RarityName},
                     {L"On death, 4.5% to revive", TEXT_COLOR_BLUE, false, Part::RarityText},
                     {L"with 30% of the HP", TEXT_COLOR_BLUE, false, Part::RarityText}};
    CHECK(TextsOf(content) == std::vector<std::wstring>{L"", L"Rarities", L"Phoenix|Legendary",
                                                        L"On death, 4.5% to revive with 30% of the HP"});
    CHECK(FindRow(content, L"Phoenix|Legendary").spans.back().tone == "orange");
}

TEST_CASE("the set's inactive options can be one running text [ui][item_tooltip]")
{
    const EnglishScope english;
    Tooltip::Content content;
    content.setName = L"Vicious";
    content.lines = {{L"Set Item option info", TEXT_COLOR_YELLOW, false, Part::SetTitle},
                     {L"Increase damage +15", TEXT_COLOR_BLUE, false, Part::SetOption},
                     {L"Increase defense +20", TEXT_COLOR_GRAY, false, Part::InactiveSetOption},
                     {L"Double damage rate 10%", TEXT_COLOR_GRAY, false, Part::InactiveSetOption},
                     {L"Increase the strength +25", TEXT_COLOR_GRAY, false, Part::InactiveSetOption}};
    CHECK(TextsOf(content) == std::vector<std::wstring>{L"", L"Set Vicious", L"Increase damage|+15",
                                                        L"Increase defense|+20", L"Double damage rate|10%",
                                                        L"Increase the strength|+25"});
    CHECK(TextsOf(content, true).back() == L"Inactive: defense +20 \x00b7 Double damage rate 10% \x00b7 strength +25");

    // It comes after the sockets; without known options it has no section.
    content.lines.push_back({L"Socket Item option info", TEXT_COLOR_PURPLE, false, Part::SocketTitle});
    content.lines.push_back({L"Socket 1: No item application", TEXT_COLOR_GRAY, false, Part::EmptySocket});
    CHECK(TextsOf(content)[1] == L"Sockets");
    CHECK(TextsOf(content)[3] == L"Set Vicious");
    content.lines.resize(1);
    CHECK(TextsOf(content).empty());
}

TEST_CASE("an item without options keeps every line of its description [ui][item_tooltip]")
{
    const EnglishScope english;
    Tooltip::Content content;
    content.lines = {{L"Box of Luck", TEXT_COLOR_YELLOW, true, Part::Name},
                     {L"\n"},
                     {L"Throw it on the ground", TEXT_COLOR_WHITE},
                     {L"\n"},
                     {L"Cannot be traded", TEXT_COLOR_DARKRED}};
    CHECK(TextsOf(content) ==
          std::vector<std::wstring>{L"Box of Luck", L"Throw it on the ground", L"", L"Cannot be traded"});
}

TEST_CASE("the item tooltip goes beside the item's window and stays on the screen [ui][item_tooltip]")
{
    const Tooltip::WindowSides docked{1200.f, 1880.f};
    CHECK(Tooltip::LeftOf(&docked, 1375.f, 430.f, 10.f, 1896.f) == doctest::Approx(760.f));
    // No room on its left: on its right.
    const Tooltip::WindowSides atLeft{0.f, 600.f};
    CHECK(Tooltip::LeftOf(&atLeft, 300.f, 430.f, 10.f, 1896.f) == doctest::Approx(610.f));
    // No window, or room on neither side: centred over the item.
    CHECK(Tooltip::LeftOf(nullptr, 900.f, 430.f, 10.f, 1896.f) == doctest::Approx(685.f));
    const Tooltip::WindowSides wide{300.f, 1600.f};
    CHECK(Tooltip::LeftOf(&wide, 1880.f, 430.f, 10.f, 1896.f) == doctest::Approx(1466.f));

    CHECK(Tooltip::TopOf(209.f, 322.f, 14.f, 941.f) == doctest::Approx(209.f));
    CHECK(Tooltip::TopOf(700.f, 322.f, 14.f, 941.f) == doctest::Approx(605.f));
    CHECK(Tooltip::TopOf(209.f, 1200.f, 14.f, 941.f) == doctest::Approx(14.f));
}
