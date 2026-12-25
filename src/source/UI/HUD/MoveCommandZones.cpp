#include "stdafx.h"
#include "UI/HUD/MoveCommandZones.h"

#include <utility>

namespace UI::MoveCommand
{
namespace
{
using mu::ui::window::MoveCommandRowEntry;
using mu::ui::window::MoveCommandZoneEntry;

constexpr std::string_view Digits = "0123456789";
constexpr const char* FirstFloor = "1";

void AddFloor(MoveCommandZoneEntry& zone, const MoveCommandRowEntry& row, std::string_view floor)
{
    MoveCommandRowEntry entry = row;
    entry.floorText = floor.empty() ? Rml::String(FirstFloor) : Rml::String(floor);
    zone.canMove = zone.canMove || row.canMove;
    zone.hasSecondLine = zone.hasSecondLine || !row.reqMasterLevelAndResets.empty();
    zone.floors.push_back(std::move(entry));
}
} // namespace

WarpName SplitWarpName(std::string_view name)
{
    const size_t lastLetter = name.find_last_not_of(Digits);
    if (lastLetter == std::string_view::npos || lastLetter + 1 == name.size())
        return {name, {}};
    return {name.substr(0, lastLetter + 1), name.substr(lastLetter + 1)};
}

std::vector<MoveCommandZoneEntry> GroupByZone(const std::vector<MoveCommandRowEntry>& rows)
{
    std::vector<MoveCommandZoneEntry> zones;
    for (const MoveCommandRowEntry& row : rows)
    {
        const WarpName name = SplitWarpName(row.mapName);
        if (zones.empty() || zones.back().name != name.zone)
        {
            zones.emplace_back();
            zones.back().name = Rml::String(name.zone);
        }
        AddFloor(zones.back(), row, name.floor);
    }

    for (MoveCommandZoneEntry& zone : zones)
    {
        zone.hasFloors = zone.floors.size() > 1;
        if (!zone.hasFloors)
            zone.name = zone.floors.front().mapName;
    }
    return zones;
}
} // namespace UI::MoveCommand
