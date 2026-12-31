#include <doctest.h>

#include "UI/HUD/Skills/MasterTreePlan.h"

#include <vector>

using namespace UI::Skills::MasterTree;

namespace
{
constexpr int kFreePoints = 100;

PlanNode Node(int index, int column, int rank, int skill, int level = 0, int required = 0)
{
    PlanNode node;
    node.index = index;
    node.column = column;
    node.rank = rank;
    node.skill = skill;
    node.level = level;
    node.maxLevel = 20;
    node.requiredSkills = {required, 0};
    return node;
}

// Two ranks of one column, where the second rank's first skill needs the first rank's.
Plan TwoRanks(int firstLevel = 0)
{
    Plan plan;
    plan.SetNodes({Node(1, 0, 1, 300, firstLevel), Node(5, 0, 2, 304, 0, 300), Node(37, 1, 1, 325)});
    return plan;
}
} // namespace

TEST_CASE("a planned level 10 opens the next rank and the skills that need it [ui][skills]")
{
    Plan plan = TwoRanks();
    CHECK(plan.Add(5, 1, kFreePoints) == 0);
    CHECK(plan.Add(1, 9, kFreePoints) == 9);
    CHECK_FALSE(plan.RequirementsMet(*plan.Find(5)));
    CHECK(plan.Add(1, 1, kFreePoints) == 1);
    CHECK(plan.RequirementsMet(*plan.Find(5)));
    CHECK(plan.Add(5, 3, kFreePoints) == 3);
    CHECK(plan.Used() == 13);
    CHECK(plan.ColumnPoints(0) == 13);
    CHECK(plan.ColumnPoints(1) == 0);
}

TEST_CASE("a rank only opens the next one of its own column [ui][skills]")
{
    Plan plan;
    plan.SetNodes({Node(1, 0, 1, 300, 20), Node(37, 1, 1, 325), Node(41, 1, 2, 326)});
    CHECK_FALSE(plan.RankOpen(*plan.Find(41)));
}

TEST_CASE("points stop at the highest level and at the free points [ui][skills]")
{
    Plan plan = TwoRanks(15);
    CHECK(plan.Add(1, 20, kFreePoints) == 5);
    CHECK(plan.Add(1, 1, kFreePoints) == 0);
    CHECK(plan.Add(37, 20, 8) == 3);
    CHECK(plan.Add(37, 1, 8) == 0);
}

TEST_CASE("a first level that costs several points comes and goes whole [ui][skills]")
{
    Plan plan;
    PlanNode node = Node(1, 0, 1, 418);
    node.maxLevel = 10;
    node.firstCost = 10;
    plan.SetNodes({node});
    CHECK(plan.Add(1, 1, 9) == 0);
    CHECK(plan.Add(1, 1, 10) == 10);
    CHECK(plan.Requests() == std::vector<RaiseRequest>{{418, 1}});
    plan.RemoveLast(1);
    CHECK(plan.Used() == 0);
}

TEST_CASE("taking a point back drops the plans that needed it [ui][skills]")
{
    Plan plan = TwoRanks();
    plan.Add(1, 10, kFreePoints);
    plan.Add(5, 4, kFreePoints);
    plan.Add(37, 2, kFreePoints);
    plan.RemoveLast(1);
    CHECK(plan.Planned(1) == 9);
    CHECK(plan.Planned(5) == 0);
    CHECK(plan.Planned(37) == 2);
    plan.RemoveLast(5);
    CHECK(plan.Used() == 11);
}

TEST_CASE("a base skill of the tree counts once it is planned, an unknown one or a missing weapon closes the skill "
          "[ui][skills]")
{
    PlanNode learned = Node(5, 0, 2, 395);
    PlanNode raising = Node(9, 0, 1, 396);
    raising.baseSkill = 395;
    raising.baseKnown = false;
    PlanNode unknown = Node(13, 0, 1, 397);
    unknown.baseSkill = 41;
    unknown.baseKnown = false;
    PlanNode unarmed = Node(17, 0, 1, 398);
    unarmed.weaponWorn = false;
    Plan plan;
    plan.SetNodes({Node(1, 0, 1, 300, 10), learned, raising, unknown, unarmed});
    CHECK(plan.Add(9, 1, kFreePoints) == 0);
    CHECK(plan.Add(5, 1, kFreePoints) == 1);
    CHECK(plan.Add(9, 1, kFreePoints) == 1);
    CHECK(plan.Add(13, 1, kFreePoints) == 0);
    CHECK(plan.Add(17, 1, kFreePoints) == 0);
    // The base skill goes first, though its rank is higher.
    CHECK(plan.Requests() == std::vector<RaiseRequest>{{395, 1}, {396, 1}});
}

TEST_CASE("the requests go rank by rank, a skill after the one it needs in the same rank [ui][skills]")
{
    Plan plan;
    plan.SetNodes({Node(1, 0, 1, 486, 0, 487), Node(2, 0, 1, 487), Node(5, 0, 2, 300), Node(37, 1, 1, 325, 4)});
    plan.Add(2, 10, kFreePoints);
    plan.Add(1, 2, kFreePoints);
    plan.Add(5, 1, kFreePoints);
    plan.Add(37, 3, kFreePoints);
    CHECK(plan.Requests() == std::vector<RaiseRequest>{{487, 10}, {486, 2}, {325, 3}, {300, 1}});
}

TEST_CASE("levels the server gives come off the plan [ui][skills]")
{
    Plan plan = TwoRanks();
    plan.Add(1, 10, kFreePoints);
    plan.Add(5, 2, kFreePoints);
    plan.SetNodes({Node(1, 0, 1, 300, 4), Node(5, 0, 2, 304, 0, 300), Node(37, 1, 1, 325)});
    CHECK(plan.Planned(1) == 6);
    CHECK(plan.Planned(5) == 2);
    CHECK(plan.Level(*plan.Find(1)) == 10);
    // Another skill in the node's place: another character.
    plan.SetNodes({Node(1, 0, 1, 578)});
    CHECK(plan.Used() == 0);
}
