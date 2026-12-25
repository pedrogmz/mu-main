#pragma once

#include "UI/HUD/MoveCommandRmlModel.h"

#include <string_view>
#include <vector>

// The warp list by zone, for a theme that shows one row per map with a button per floor
// ("Devias", "Devias2", "Devias3" are the floors 1 to 3 of the zone "Devias").
namespace UI::MoveCommand
{
// A warp's shown name taken apart: "Devias2" is the floor "2" of "Devias". A name without a number at its
// end, or with nothing before it, is all zone and has no floor.
struct WarpName
{
    std::string_view zone;
    std::string_view floor;
};
WarpName SplitWarpName(std::string_view name);

// The rows by zone, in their order: neighbouring rows of one zone become its floors, and a floor without a
// number is the first. A warp alone in its zone keeps its whole name.
std::vector<mu::ui::window::MoveCommandZoneEntry>
GroupByZone(const std::vector<mu::ui::window::MoveCommandRowEntry>& rows);
} // namespace UI::MoveCommand
