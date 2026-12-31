#include "stdafx.h"

#include "GameLogic/Items/ItemRarities.h"

#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Items/ItemRarityTexts.h"
#include "I18N/All.h"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace GameLogic::Items
{
namespace
{
constexpr int MaximumRoll = 100;
constexpr int RareRoll = 40;
constexpr int EpicRoll = 65;
constexpr int LegendaryRoll = 85;
constexpr int MythicRoll = 97;

// A tooltip line longer than this is broken at a space, so that the tooltip does not get wider than its other lines.
constexpr size_t TooltipLineLength = 48;

// The dye of a Chromatic item is light enough to still show the texture under it.
constexpr float DyeSaturation = 0.75f;

struct GrantedSkill
{
    ItemRarityKind rarity;
    int skill;
};

constexpr std::array<GrantedSkill, 5> GrantedSkills{{
    {ItemRarityKind::SkillSwellLife, AT_SKILL_SWELL_LIFE},
    {ItemRarityKind::SkillSoulBarrier, AT_SKILL_SOUL_BARRIER},
    {ItemRarityKind::SkillGreaterDamage, AT_SKILL_ATTACK},
    {ItemRarityKind::SkillGreaterDefense, AT_SKILL_DEFENSE},
    {ItemRarityKind::SkillHeal, AT_SKILL_HEALING},
}};

const ItemRarityText* FindRarityText(int number)
{
    const auto* const found =
        std::ranges::find_if(ItemRarityTexts, [number](const ItemRarityText& text) { return text.number == number; });
    return found != std::end(ItemRarityTexts) ? found : nullptr;
}

bool IsFixed(const ItemRarityText& text)
{
    return text.minimumTenths == 0 && text.maximumTenths == 0;
}

int CountOf(const ITEM& item)
{
    return std::min<int>(item.RarityCount, MAX_ITEM_RARITIES);
}

bool IsSpanish()
{
    return std::string_view(I18N::GetCurrentLocale()).starts_with("es");
}

struct GradeLook
{
    const wchar_t* nameEn;
    const wchar_t* nameEs;
    int color;
};

GradeLook LookOf(ItemRarityGrade grade)
{
    switch (grade)
    {
    case ItemRarityGrade::Common:
        return {L"Common", L"Com\x00fa" L"n", TEXT_COLOR_WHITE};
    case ItemRarityGrade::Rare:
        return {L"Rare", L"Rara", TEXT_COLOR_BLUE};
    case ItemRarityGrade::Epic:
        return {L"Epic", L"\x00c9" L"pica", TEXT_COLOR_VIOLET};
    case ItemRarityGrade::Legendary:
        return {L"Legendary", L"Legendaria", TEXT_COLOR_ORANGE};
    case ItemRarityGrade::Mythic:
        return {L"Mythic", L"M\x00ed" L"tica", TEXT_COLOR_RED};
    case ItemRarityGrade::Unique:
        break;
    }
    return {L"Unique", L"\x00da" L"nica", TEXT_COLOR_YELLOW};
}

std::wstring ValueText(int tenths)
{
    std::wstring text = std::to_wstring(tenths / 10);
    if (tenths % 10 != 0)
    {
        text += L"." + std::to_wstring(tenths % 10);
    }
    return text;
}

// The full red, green and blue of a hue from 0 to 1.
std::array<float, 3> ColorOfHue(float hue)
{
    const auto channel = [hue](float offset)
    {
        const float position = std::fmod(hue + offset, 1.f) * 6.f;
        const float strength = std::clamp(std::fabs(position - 3.f) - 1.f, 0.f, 1.f);
        return 1.f - DyeSaturation + DyeSaturation * strength;
    };
    return {channel(0.f), channel(2.f / 3.f), channel(1.f / 3.f)};
}

int WriteLine(int textNum, std::wstring_view text, int color, ItemTooltipPart part)
{
    if (textNum >= MaxTextListRows)
    {
        return textNum;
    }
    mu_swprintf(TextList[textNum], L"%ls", std::wstring(text).c_str());
    TextListColor[textNum] = color;
    TextBold[textNum] = false;
    TextListPart[textNum] = part;
    return textNum + 1;
}

int WriteBrokenLine(int textNum, std::wstring_view text, int color, ItemTooltipPart part)
{
    while (text.size() > TooltipLineLength)
    {
        const size_t space = text.rfind(L' ', TooltipLineLength);
        if (space == std::wstring_view::npos || space == 0)
        {
            break;
        }
        textNum = WriteLine(textNum, text.substr(0, space), color, part);
        text.remove_prefix(space + 1);
    }
    return WriteLine(textNum, text, color, part);
}
} // namespace

int ItemRarityValueInTenths(int minimumTenths, int maximumTenths, int roll)
{
    const int valid = std::clamp(roll, 1, MaximumRoll);
    return minimumTenths + ((maximumTenths - minimumTenths) * (valid - 1) + 49) / (MaximumRoll - 1);
}

ItemRarityGrade ItemRarityGradeOf(int number, int roll)
{
    const ItemRarityText* text = FindRarityText(number);
    if (text == nullptr || IsFixed(*text))
    {
        return ItemRarityGrade::Unique;
    }
    if (roll >= MythicRoll)
    {
        return ItemRarityGrade::Mythic;
    }
    if (roll >= LegendaryRoll)
    {
        return ItemRarityGrade::Legendary;
    }
    if (roll >= EpicRoll)
    {
        return ItemRarityGrade::Epic;
    }
    return roll >= RareRoll ? ItemRarityGrade::Rare : ItemRarityGrade::Common;
}

int ItemRarityValue(const ITEM& item, ItemRarityKind kind)
{
    int tenths = 0;
    for (int i = 0; i < CountOf(item); ++i)
    {
        const ItemRarityText* text = FindRarityText(item.RarityNumber[i]);
        if (text != nullptr && text->number == static_cast<int>(kind))
        {
            tenths += ItemRarityValueInTenths(text->minimumTenths, text->maximumTenths, item.RarityRoll[i]);
        }
    }
    return tenths / 10;
}

bool HasRarity(const ITEM& item, ItemRarityKind kind)
{
    for (int i = 0; i < CountOf(item); ++i)
    {
        if (item.RarityNumber[i] == static_cast<int>(kind))
        {
            return true;
        }
    }
    return false;
}

bool IsSkillGrantedToHero(int skill)
{
    const auto granted =
        std::ranges::find_if(GrantedSkills, [skill](const GrantedSkill& entry) { return entry.skill == skill; });
    if (granted == GrantedSkills.end() || CharacterMachine == nullptr)
    {
        return false;
    }
    for (int slot = 0; slot < MAX_EQUIPMENT; ++slot)
    {
        const ITEM* item = CharacterMachine->GetEffectiveEquipment(slot);
        if (item->Type != -1 && item->Durability != 0 && HasRarity(*item, granted->rarity))
        {
            return true;
        }
    }
    return false;
}

bool HasRerollableRarity(const ITEM& item)
{
    for (int i = 0; i < CountOf(item); ++i)
    {
        const ItemRarityText* text = FindRarityText(item.RarityNumber[i]);
        if (text != nullptr && !IsFixed(*text))
        {
            return true;
        }
    }
    return false;
}

std::optional<std::array<float, 3>> ItemTintOf(const ITEM& item)
{
    for (int i = 0; i < CountOf(item); ++i)
    {
        if (item.RarityNumber[i] == static_cast<int>(ItemRarityKind::Chromatic))
        {
            return ColorOfHue(static_cast<float>(item.RarityRoll[i]) / MaximumRoll);
        }
    }
    return std::nullopt;
}

int AttachItemRarityTooltip(const ITEM& item, int textNum, int& skipNum)
{
    const int count = CountOf(item);
    if (count == 0)
    {
        return textNum;
    }

    const bool spanish = IsSpanish();
    const auto writeGap = [&]
    {
        const int next = WriteLine(textNum, L"\n", TEXT_COLOR_WHITE, ItemTooltipPart::Other);
        skipNum += next - textNum;
        textNum = next;
    };

    writeGap();
    textNum = WriteLine(textNum, spanish ? L"Rarezas" : L"Rarities", TEXT_COLOR_PURPLE, ItemTooltipPart::RarityTitle);
    writeGap();
    for (int i = 0; i < count; ++i)
    {
        const ItemRarityText* text = FindRarityText(item.RarityNumber[i]);
        if (text == nullptr)
        {
            continue;
        }

        const int roll = item.RarityRoll[i];
        const GradeLook look = LookOf(ItemRarityGradeOf(text->number, roll));
        std::wstring name = spanish ? text->nameEs : text->nameEn;
        name += L" (";
        name += spanish ? look.nameEs : look.nameEn;
        name += L")";
        textNum = WriteLine(textNum, name, look.color, ItemTooltipPart::RarityName);

        constexpr std::wstring_view placeholder = L"{v}";
        std::wstring effect = spanish ? text->textEs : text->textEn;
        if (const size_t at = effect.find(placeholder); at != std::wstring::npos)
        {
            effect.replace(at, placeholder.size(),
                           ValueText(ItemRarityValueInTenths(text->minimumTenths, text->maximumTenths, roll)));
        }
        textNum = WriteBrokenLine(textNum, effect, TEXT_COLOR_BLUE, ItemTooltipPart::RarityText);
    }
    return textNum;
}
} // namespace GameLogic::Items
