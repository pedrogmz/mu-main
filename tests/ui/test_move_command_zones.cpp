#include "UI/HUD/MoveCommandZones.h"

#include <doctest.h>

using mu::ui::window::MoveCommandRowEntry;
using UI::MoveCommand::GroupByZone;
using UI::MoveCommand::SplitWarpName;

namespace
{
std::vector<MoveCommandRowEntry> Rows(std::initializer_list<const char*> names)
{
    std::vector<MoveCommandRowEntry> rows;
    for (const char* name : names)
    {
        MoveCommandRowEntry row;
        row.mapName = name;
        row.index = static_cast<int>(rows.size());
        rows.push_back(row);
    }
    return rows;
}
} // namespace

TEST_CASE("a warp name splits into its zone and floor [ui][warp]")
{
    CHECK(SplitWarpName("Devias").zone == "Devias");
    CHECK(SplitWarpName("Devias").floor.empty());
    CHECK(SplitWarpName("LostTower7").zone == "LostTower");
    CHECK(SplitWarpName("LostTower7").floor == "7");
    CHECK(SplitWarpName("Event12").floor == "12");
    CHECK(SplitWarpName("42").zone == "42");
    CHECK(SplitWarpName("42").floor.empty());
    CHECK(SplitWarpName("").zone.empty());
}

TEST_CASE("neighbouring warps of one map are the floors of its zone [ui][warp]")
{
    const auto zones = GroupByZone(Rows({"Arena", "Devias", "Devias2", "Devias3", "Aida1", "Aida2"}));
    REQUIRE(zones.size() == 3);
    CHECK(zones[0].name == "Arena");
    CHECK_FALSE(zones[0].hasFloors);
    CHECK(zones[1].name == "Devias");
    CHECK(zones[1].hasFloors);
    REQUIRE(zones[1].floors.size() == 3);
    CHECK(zones[1].floors[0].floorText == "1");
    CHECK(zones[1].floors[2].floorText == "3");
    // The floor warps to its own list entry.
    CHECK(zones[1].floors[2].index == 3);
    CHECK(zones[2].name == "Aida");
    CHECK(zones[2].floors[1].floorText == "2");
}

TEST_CASE("a warp alone in its zone keeps its whole name [ui][warp]")
{
    const auto zones = GroupByZone(Rows({"Karutan2", "Devias", "Arena", "Devias2"}));
    REQUIRE(zones.size() == 4);
    CHECK(zones[0].name == "Karutan2");
    CHECK_FALSE(zones[0].hasFloors);
    CHECK(zones[3].name == "Devias2");
    CHECK(GroupByZone({}).empty());
}

TEST_CASE("a zone is open when one of its floors is [ui][warp]")
{
    auto rows = Rows({"Atlans", "Atlans2", "Tarkan"});
    rows[0].canMove = true;
    rows[1].reqMasterLevelAndResets = "R 2";
    const auto zones = GroupByZone(rows);
    REQUIRE(zones.size() == 2);
    CHECK(zones[0].canMove);
    CHECK(zones[0].hasSecondLine);
    CHECK_FALSE(zones[0].floors[1].canMove);
    CHECK_FALSE(zones[1].canMove);
    CHECK_FALSE(zones[1].hasSecondLine);
}
