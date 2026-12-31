#include "stdafx.h"
#include "UI/Tooltip/ItemTooltipRows.h"

#include "I18N/All.h"

#include <algorithm>
#include <cwctype>
#include <optional>
#include <utility>

namespace UI::Items::Tooltip
{
namespace
{
constexpr std::string_view RoleText = "text";
constexpr std::string_view RoleValue = "value";
constexpr std::string_view RoleNumber = "number";
constexpr std::string_view RoleFact = "fact"; // stands apart from the facts beside it
constexpr std::string_view RoleNeed = "need"; // a part of the sentence of the requirements

constexpr std::string_view TonePlain = "plain";
constexpr std::string_view ToneValue = "value";
constexpr std::string_view ToneRed = "red";
constexpr std::string_view ToneYellow = "yellow";
constexpr std::string_view ToneOff = "off";
constexpr std::string_view ToneClass = "class";
constexpr std::string_view ToneTitle = "title";

constexpr std::wstring_view Digits = L"0123456789";
constexpr std::wstring_view LabelEnd = L": ";
constexpr std::wstring_view InactiveSeparator = L" \x00b7 ";
// The articles the languages of the game write after a verb.
constexpr std::wstring_view Articles[] = {L"the", L"la", L"el", L"los", L"las", L"le",  L"les", L"a",
                                          L"o",   L"os", L"as", L"der", L"die", L"das", L"den"};

std::string_view ToneOfColor(int color)
{
    switch (color)
    {
    case TEXT_COLOR_BLUE:
        return "blue";
    case TEXT_COLOR_GRAY:
        return ToneOff;
    case TEXT_COLOR_RED:
    case TEXT_COLOR_DARKRED:
        return ToneRed;
    case TEXT_COLOR_YELLOW:
    case TEXT_COLOR_DARKYELLOW:
        return ToneYellow;
    case TEXT_COLOR_GREEN:
    case TEXT_COLOR_GREEN_BLUE:
        return "green";
    case TEXT_COLOR_PURPLE:
    case TEXT_COLOR_REDPURPLE:
        return "pink";
    case TEXT_COLOR_VIOLET:
        return "violet";
    case TEXT_COLOR_ORANGE:
        return "orange";
    case TEXT_COLOR_DARKBLUE:
        return "blue";
    default:
        return TonePlain;
    }
}

struct LabelAndValue
{
    std::wstring label;
    std::wstring value;
};

// "Increase Max HP +4%" as its text and "+4%"; the whole text as the label when it does not end in a value.
LabelAndValue SplitValue(std::wstring_view text)
{
    const size_t space = text.rfind(L' ');
    if (space == std::wstring_view::npos || space == 0)
        return {std::wstring(text), {}};
    const std::wstring_view last = text.substr(space + 1);
    const bool isNumber = !last.empty() && last.find_first_of(Digits) != std::wstring_view::npos &&
                          last.find_first_not_of(L"+-0123456789.,%") == std::wstring_view::npos;
    // "+level/20" too.
    const bool isValue = isNumber || (last.size() > 1 && last.front() == L'+');
    if (!isValue)
        return {std::wstring(text), {}};
    return {std::wstring(text.substr(0, space)), std::wstring(last)};
}

// "Defense: 158" as "Defense" and "158".
LabelAndValue SplitLabel(std::wstring_view text)
{
    const size_t colon = text.find(LabelEnd);
    if (colon == std::wstring_view::npos)
        return {std::wstring(text), {}};
    std::wstring_view value = text.substr(colon + LabelEnd.size());
    if (value.size() > 2 && value.front() == L'[' && value.back() == L']')
        value = value.substr(1, value.size() - 2);
    // Some texts have a space before the colon: "Selling price : 100".
    std::wstring_view label = text.substr(0, colon);
    if (label.ends_with(L' '))
        label.remove_suffix(1);
    return {std::wstring(label), std::wstring(value)};
}

// The last number of a text with its sign and "%": "+25%" of "Luck (success rate of Jewel of Soul +25%)".
std::wstring LastNumber(std::wstring_view text)
{
    const size_t lastDigit = text.find_last_of(Digits);
    if (lastDigit == std::wstring_view::npos)
        return {};
    size_t end = lastDigit + 1;
    if (end < text.size() && text[end] == L'%')
        ++end;
    size_t begin = text.find_last_not_of(L"0123456789.,", lastDigit);
    begin = begin == std::wstring_view::npos ? 0 : begin + 1;
    if (begin > 0 && text[begin - 1] == L'+')
        --begin;
    return std::wstring(text.substr(begin, end - begin));
}

// Kept on one line.
std::wstring Unbroken(std::wstring text)
{
    std::ranges::replace(text, L' ', L'\x00a0');
    return text;
}

// The tone of a stat's, a requirement's or a price's value: its own only when its color says something about it (a
// missing requirement, a value the harmony option changed); the others are the item's name's or its excellence.
std::string_view FactTone(int color)
{
    const std::string_view tone = ToneOfColor(color);
    return tone == ToneRed || tone == ToneYellow ? tone : ToneValue;
}

std::wstring FirstWord(const std::wstring& text)
{
    return text.substr(0, text.find(L' '));
}

// "Aumentar la fuerza +10" -> "fuerza +10": without its first word and the article it leaves behind.
std::wstring WithoutFirstWord(const std::wstring& text)
{
    std::wstring rest = text.substr(FirstWord(text).size() + 1);
    const std::wstring article = FirstWord(rest);
    if (article.size() < rest.size() && std::ranges::find(Articles, article) != std::end(Articles))
        rest.erase(0, article.size() + 1);
    return rest;
}

const wchar_t* RequirementName(ItemTooltipPart part)
{
    switch (part)
    {
    case ItemTooltipPart::RequiredLevel:
        return I18N::Game::ItemTooltipLevel;
    case ItemTooltipPart::RequiredStrength:
        return I18N::Game::ItemTooltipStrength;
    case ItemTooltipPart::RequiredAgility:
        return I18N::Game::ItemTooltipAgility;
    case ItemTooltipPart::RequiredVitality:
        return I18N::Game::ItemTooltipVitality;
    case ItemTooltipPart::RequiredEnergy:
        return I18N::Game::ItemTooltipEnergy;
    case ItemTooltipPart::RequiredCommand:
        return I18N::Game::ItemTooltipCommand;
    default:
        return nullptr;
    }
}

class RowBuilder
{
public:
    RowBuilder(const Content& content, bool joinInactive) : m_Content(content), m_JoinInactive(joinInactive) {}

    std::vector<Row> Build()
    {
        // The set comes last: it is the longest, and the same on every item of it.
        for (const bool ofSet : {false, true})
        {
            for (const ItemTooltipLine& line : m_Content.lines)
            {
                if (IsOfSet(line.part) == ofSet)
                    Add(line);
            }
        }
        FinishLuck();
        FinishAncientBonus();
        FinishInactive();
        FinishRequirements();
        RemoveEmptySections();
        return std::move(m_Rows);
    }

private:
    static bool IsOfSet(ItemTooltipPart part)
    {
        return part == ItemTooltipPart::SetTitle || part == ItemTooltipPart::SetOption ||
               part == ItemTooltipPart::InactiveSetOption;
    }

    // A title with nothing under it: the set of an item when no piece of it is worn.
    void RemoveEmptySections()
    {
        for (size_t row = m_Rows.size(); row-- > 0;)
        {
            const bool isTitle = m_Rows[row].kind == RowKind::Section || m_Rows[row].kind == RowKind::Cut;
            const bool isLast = row + 1 == m_Rows.size();
            const bool isEmpty =
                isLast || (m_Rows[row].kind == RowKind::Section && m_Rows[row + 1].kind == RowKind::Section);
            if (isTitle && isEmpty)
                m_Rows.erase(m_Rows.begin() + static_cast<std::ptrdiff_t>(row));
        }
    }

    void Add(const ItemTooltipLine& line)
    {
        if (line.text.empty() || line.text == L"\n" || line.text == L" ")
        {
            m_BlankBefore = true;
            return;
        }
        if (line.part != ItemTooltipPart::Luck)
            FinishLuck();
        if (line.part != ItemTooltipPart::Luck && line.part != ItemTooltipPart::Option &&
            line.part != ItemTooltipPart::AncientBonus)
        {
            FinishAncientBonus();
        }
        if (line.part != ItemTooltipPart::InactiveSetOption)
            FinishInactive();
        AddText(line);
        m_BlankBefore = false;
    }

    void AddText(const ItemTooltipLine& line)
    {
        switch (line.part)
        {
        case ItemTooltipPart::Price:
            m_Prices.push_back(line);
            return;
        case ItemTooltipPart::Name:
            AddName(line);
            return;
        case ItemTooltipPart::Stat:
            AddStat(line);
            return;
        case ItemTooltipPart::RequiredLevel:
        case ItemTooltipPart::RequiredStrength:
        case ItemTooltipPart::RequiredAgility:
        case ItemTooltipPart::RequiredVitality:
        case ItemTooltipPart::RequiredEnergy:
        case ItemTooltipPart::RequiredCommand:
            AddRequirement(line);
            return;
        case ItemTooltipPart::Missing:
            AddMissing(line);
            return;
        case ItemTooltipPart::Class:
            AddClasses();
            return;
        case ItemTooltipPart::Guardian:
            AddOption(line.text, "pink", "pink");
            return;
        case ItemTooltipPart::Harmony:
            AddOption(line.text, ToneOfColor(line.color), ToneOfColor(line.color));
            return;
        case ItemTooltipPart::AncientBonus:
            m_AncientBonus.push_back(line.text);
            return;
        case ItemTooltipPart::Luck:
            m_Luck.push_back(line.text);
            return;
        case ItemTooltipPart::Option:
            AddOption(line.text, line.color == TEXT_COLOR_BLUE ? TonePlain : ToneOfColor(line.color), ToneValue);
            return;
        case ItemTooltipPart::Excellent:
            AddOption(line.text, "blue", ToneValue);
            return;
        case ItemTooltipPart::SocketTitle:
            OpenSection(I18N::Game::ItemTooltipSockets);
            m_SocketNumber = 0;
            return;
        case ItemTooltipPart::Socket:
            AddSocket(line);
            return;
        case ItemTooltipPart::EmptySocket:
            AddNumbered(I18N::Game::ItemTooltipEmptySocket, {}, ToneOff);
            return;
        case ItemTooltipPart::SocketBonusTitle:
            return; // the bonus names itself
        case ItemTooltipPart::SocketBonus:
            AddSocketBonus(line);
            return;
        case ItemTooltipPart::RarityTitle:
            OpenSection(line.text);
            return;
        case ItemTooltipPart::RarityName:
            AddRarityName(line);
            return;
        case ItemTooltipPart::RarityText:
            AddRarityText(line);
            return;
        case ItemTooltipPart::SetTitle:
            OpenSection(std::wstring(I18N::Game::ItemTooltipSet) + L" " + m_Content.setName);
            return;
        case ItemTooltipPart::SetOption:
            AddSplit(line.text, "green", ToneValue);
            return;
        case ItemTooltipPart::InactiveSetOption:
            AddInactive(line);
            return;
        case ItemTooltipPart::Other:
            AddOther(line);
            return;
        }
    }

    void AddName(const ItemTooltipLine& line)
    {
        // "+15" stays with the word before it.
        std::wstring name = line.text;
        for (size_t plus = name.find(L" +"); plus != std::wstring::npos; plus = name.find(L" +", plus + 1))
            name[plus] = L'\x00a0';
        m_Rows.push_back({RowKind::Name, {{std::move(name), ToneOfColor(line.color), RoleText}}});
        for (const ItemTooltipLine& price : m_Prices)
        {
            LabelAndValue split = SplitLabel(price.text);
            Row row{RowKind::Facts, {}};
            if (split.value.empty())
                row.spans.push_back({std::move(split.label), ToneOfColor(price.color), RoleText});
            else
            {
                row.spans.push_back(
                    {std::move(split.label), TonePlain, RoleFact, std::move(split.value), FactTone(price.color)});
            }
            m_Rows.push_back(std::move(row));
        }
    }

    // The row of `kind` of facts that is being filled, begun with the first of them.
    Row& FactsRow(std::optional<size_t>& index)
    {
        if (!index)
        {
            index = m_Rows.size();
            m_Rows.push_back({RowKind::Facts, {}});
        }
        return m_Rows[*index];
    }

    void AddStat(const ItemTooltipLine& line)
    {
        LabelAndValue split = SplitLabel(line.text);
        FactsRow(m_Stats).spans.push_back(
            {std::move(split.label), TonePlain, RoleFact, std::move(split.value), FactTone(line.color)});
    }

    void AddRequirement(const ItemTooltipLine& line)
    {
        Row& row = FactsRow(m_Requirements);
        const bool isFirst = row.spans.empty();
        std::wstring name = RequirementName(line.part);
        if (isFirst)
            name = std::wstring(I18N::Game::ItemTooltipRequires) + L" " + name;
        else
        {
            AppendToSpan(row.spans.back(), L",");
            m_LastRequirement = row.spans.size();
        }
        row.spans.push_back({std::move(name), TonePlain, RoleNeed, LastNumber(line.text), FactTone(line.color)});
    }

    static void AppendToSpan(Span& span, std::wstring_view text)
    {
        (span.value.empty() ? span.text : span.value) += text;
    }

    // "level 380, strength 617 and agility 236".
    void FinishRequirements()
    {
        if (!m_LastRequirement)
            return;
        std::vector<Span>& spans = m_Rows[*m_Requirements].spans;
        Span& before = spans[*m_LastRequirement - 1];
        (before.value.empty() ? before.text : before.value).pop_back();
        Span& last = spans[*m_LastRequirement];
        last.text = std::wstring(I18N::Game::ItemTooltipAnd) + L" " + last.text;
    }

    void AddMissing(const ItemTooltipLine& line)
    {
        FactsRow(m_Requirements).spans.push_back({line.text, ToneRed, RoleNeed});
    }

    // All of them at their first line: in red when the hero is none of them.
    void AddClasses()
    {
        if (m_ClassesDone)
            return;
        m_ClassesDone = true;
        std::wstring names;
        for (const ItemTooltipClass& itemClass : m_Content.classes)
        {
            std::wstring name = itemClass.name;
            if (!name.empty())
                name.front() = static_cast<wchar_t>(std::towupper(name.front()));
            names += (names.empty() ? L"" : L", ") + Unbroken(std::move(name));
        }
        const bool usable = std::ranges::any_of(m_Content.classes, &ItemTooltipClass::usable);
        m_Rows.push_back({RowKind::Facts, {{std::move(names), usable ? ToneClass : ToneRed, RoleText}}});
    }

    void AddOther(const ItemTooltipLine& line)
    {
        const std::string_view last = m_Rows.empty() ? RowKind::Name : m_Rows.back().kind;
        const bool endsList = last == RowKind::Option || last == RowKind::Note;
        if (endsList || (m_BlankBefore && last == RowKind::Text))
            m_Rows.push_back({RowKind::Gap, {}});
        m_Rows.push_back({RowKind::Text, {{line.text, ToneOfColor(line.color), RoleText}}});
    }

    void OpenSection(std::wstring title)
    {
        if (!m_HasSection)
            m_Rows.push_back({RowKind::Cut, {}});
        m_HasSection = true;
        m_Rows.push_back({RowKind::Section, {{std::move(title), ToneTitle, RoleText}}});
    }

    void OpenOptions()
    {
        if (!m_OptionsOpen)
            OpenSection(I18N::Game::ItemTooltipOptions);
        m_OptionsOpen = true;
    }

    void AddSplit(std::wstring_view text, std::string_view tone, std::string_view valueTone)
    {
        LabelAndValue split = SplitValue(text);
        Row row{RowKind::Option, {{std::move(split.label), tone, RoleText}}};
        if (!split.value.empty())
            row.spans.push_back({std::move(split.value), valueTone, RoleValue});
        m_Rows.push_back(std::move(row));
    }

    void AddOption(std::wstring_view text, std::string_view tone, std::string_view valueTone)
    {
        OpenOptions();
        AddSplit(text, tone, valueTone);
    }

    // The luck option's two lines as one: "Luck: Jewel of Soul +25%, critical +5%".
    void FinishLuck()
    {
        constexpr size_t LuckLines = 2;
        if (m_Luck.empty())
            return;
        OpenOptions();
        if (m_Luck.size() == LuckLines)
        {
            m_Rows.push_back({RowKind::Note,
                              {{std::wstring(I18N::Game::ItemTooltipLuckSoul) + L" ", TonePlain, RoleText},
                               {LastNumber(m_Luck[0]), ToneValue, RoleText},
                               {std::wstring(L", ") + I18N::Game::ItemTooltipLuckCritical + L" ", TonePlain, RoleText},
                               {LastNumber(m_Luck[1]), ToneValue, RoleText}}});
        }
        else
        {
            for (const std::wstring& text : m_Luck)
                AddSplit(text, TonePlain, ToneValue);
        }
        m_Luck.clear();
    }

    // After the luck and the additional option, before the excellent ones.
    void FinishAncientBonus()
    {
        for (const std::wstring& text : m_AncientBonus)
            AddOption(text, "green", ToneValue);
        m_AncientBonus.clear();
    }

    void AddNumbered(std::wstring text, std::wstring value, std::string_view tone)
    {
        Row row{RowKind::Option,
                {{std::to_wstring(++m_SocketNumber), ToneOff, RoleNumber}, {std::move(text), tone, RoleText}}};
        if (!value.empty())
            row.spans.push_back({std::move(value), ToneValue, RoleValue});
        m_Rows.push_back(std::move(row));
    }

    // "Socket 1: Water(Defense increase +30)" as 1, "Water: Defense increase" and "+30".
    void AddSocket(const ItemTooltipLine& line)
    {
        const size_t colon = line.text.find(LabelEnd);
        std::wstring text = colon == std::wstring::npos ? line.text : line.text.substr(colon + LabelEnd.size());
        const size_t open = text.find(L'(');
        if (open != std::wstring::npos && text.back() == L')')
        {
            text.pop_back();
            text.replace(open, 1, LabelEnd);
        }
        LabelAndValue split = SplitValue(text);
        AddNumbered(std::move(split.label), std::move(split.value), TonePlain);
    }

    void AddSocketBonus(const ItemTooltipLine& line)
    {
        AddSplit(std::wstring(I18N::Game::ItemTooltipSocketBonus) + std::wstring(LabelEnd) + line.text, "amber",
                 ToneValue);
    }

    // "Phoenix (Legendary)" as the name and, at the right, its grade.
    void AddRarityName(const ItemTooltipLine& line)
    {
        const std::string_view tone = ToneOfColor(line.color);
        const size_t open = line.text.rfind(L" (");
        if (open == std::wstring::npos || line.text.back() != L')')
        {
            m_Rows.push_back({RowKind::Option, {{line.text, tone, RoleText}}});
            return;
        }
        const size_t grade = open + 2;
        m_Rows.push_back({RowKind::Option,
                          {{line.text.substr(0, open), tone, RoleText},
                           {line.text.substr(grade, line.text.size() - grade - 1), tone, RoleValue}}});
    }

    // Its lines were broken for the width of the other themes' tooltip: this one breaks them itself.
    void AddRarityText(const ItemTooltipLine& line)
    {
        if (!m_Rows.empty() && m_Rows.back().kind == RowKind::Note)
            m_Rows.back().spans.front().text += L" " + line.text;
        else
            m_Rows.push_back({RowKind::Note, {{line.text, TonePlain, RoleText}}});
    }

    void AddInactive(const ItemTooltipLine& line)
    {
        if (m_JoinInactive)
            m_Inactive.push_back(line.text);
        else
            AddSplit(line.text, ToneOff, ToneOff);
    }

    // A first word several of them have ("Increase") says nothing in the joined text.
    void FinishInactive()
    {
        if (m_Inactive.empty())
            return;
        std::wstring joined;
        for (const std::wstring& text : m_Inactive)
        {
            const std::wstring word = FirstWord(text);
            const auto sameWord = [&word](const std::wstring& other) { return FirstWord(other) == word; };
            const bool isRepeated = word.size() < text.size() && std::ranges::count_if(m_Inactive, sameWord) > 1;
            joined += joined.empty() ? L"" : std::wstring(InactiveSeparator);
            joined += isRepeated ? WithoutFirstWord(text) : text;
        }
        m_Rows.push_back(
            {RowKind::Note,
             {{std::wstring(I18N::Game::ItemTooltipInactive) + std::wstring(LabelEnd) + joined, ToneOff, RoleText}}});
        m_Inactive.clear();
    }

    const Content& m_Content;
    const bool m_JoinInactive;
    std::vector<Row> m_Rows;
    std::vector<ItemTooltipLine> m_Prices;
    std::vector<std::wstring> m_Luck;
    std::vector<std::wstring> m_AncientBonus;
    std::vector<std::wstring> m_Inactive;
    std::optional<size_t> m_Stats;
    std::optional<size_t> m_Requirements;
    // The span of its last requirement's name, when it is not the only one.
    std::optional<size_t> m_LastRequirement;
    int m_SocketNumber = 0;
    bool m_BlankBefore = false;
    bool m_ClassesDone = false;
    bool m_HasSection = false;
    bool m_OptionsOpen = false;
};
} // namespace

std::vector<Row> BuildRows(const Content& content, bool joinInactive)
{
    return RowBuilder(content, joinInactive).Build();
}
} // namespace UI::Items::Tooltip
