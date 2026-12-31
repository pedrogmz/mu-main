#pragma once

#include <string>
#include <string_view>
#include <vector>

// What a row of an item's information tooltip says, for a theme that lays the tooltip out in sections
// (UI/Tooltip/ItemTooltipRows.h). The other themes draw every row alike and ignore it.
enum class ItemTooltipPart
{
    Other, // a description, a blank row or anything without a place of its own
    Price,
    Name,
    Stat, // "Defense: 158"
    RequiredLevel,
    RequiredStrength,
    RequiredAgility,
    RequiredVitality,
    RequiredEnergy,
    RequiredCommand,
    Missing, // "(lacking 12)", after the requirement it belongs to
    Class,
    Guardian, // the level 380 options
    Harmony,
    AncientBonus,
    Luck,
    Option, // the additional option and the item's skill
    Excellent,
    SocketTitle,
    Socket,
    EmptySocket,
    SocketBonusTitle,
    SocketBonus,
    RarityTitle,
    RarityName,
    RarityText,
    SetTitle,
    SetOption,
    InactiveSetOption,
};

// A class that can use the item, and whether the hero is one.
struct ItemTooltipClass
{
    std::wstring name;
    bool usable = false;

    bool operator==(const ItemTooltipClass&) const = default;
};

namespace Engine::Items
{
// The part of a line of the tooltip layouts, from the shared text of Tooltip.json it shows.
ItemTooltipPart PartOfTooltipText(std::string_view textName);
} // namespace Engine::Items
