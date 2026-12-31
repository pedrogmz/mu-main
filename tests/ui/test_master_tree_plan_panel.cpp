#include "stdafx.h"

#include <doctest.h>

#include "UI/HUD/Skills/MasterTreePlanPanel.h"

#include <algorithm>
#include <chrono>
#include <string>
#include <vector>

using namespace UI::Skills::MasterTree;

namespace
{
const PlanPanel::Clock::time_point kStart{};

PlanNode Node(int index, int slot, int rank, int skill, int level = 0, int required = 0)
{
    PlanNode node;
    node.index = index;
    node.slot = slot;
    node.rank = rank;
    node.skill = skill;
    node.level = level;
    node.maxLevel = 20;
    node.requiredSkills = {required, 0};
    return node;
}

PlanSkill Skill(int index)
{
    PlanSkill skill;
    skill.index = index;
    skill.name = L"Skill";
    skill.effect = L"Defense#+%0.2f%%";
    skill.levelValues = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
    return skill;
}

PlanHeader Header(int freePoints)
{
    PlanHeader header;
    header.freePoints = freePoints;
    header.columns = {L"One: %d", L"Two: %d", L"Three: %d"};
    return header;
}

PlanPanel Panel(int freePoints)
{
    PlanPanel panel;
    panel.SetSkills({Skill(1), Skill(5)});
    panel.SetState(Header(freePoints), {Node(1, 0, 1, 300), Node(5, 0, 2, 304, 0, 300)}, kStart);
    return panel;
}

std::vector<std::string> Kinds(const std::vector<PlanModel::Link>& links)
{
    std::vector<std::string> kinds;
    for (const PlanModel::Link& link : links)
    {
        kinds.push_back(link.kind + std::to_string(link.slot) + std::to_string(link.rank));
    }
    std::sort(kinds.begin(), kinds.end());
    return kinds;
}
} // namespace

TEST_CASE("the panel shows the planned points everywhere at once [ui][skills]")
{
    PlanPanel panel = Panel(12);
    panel.PickNode(1);
    panel.Add(3);
    CHECK(panel.IsDirty());
    const PlanModel model = panel.MakeModel();
    CHECK_FALSE(panel.IsDirty());
    CHECK(model.freePoints == "9");
    CHECK(model.branches[0].text == "One: 3");
    CHECK(model.cards[0].level == "3/20");
    CHECK(model.cards[0].planned == "15.0%");
    CHECK(model.cards[1].locked);
    CHECK(model.planned == "+3");
    CHECK(model.effect == "Defense +3.00%");
    CHECK(model.canApply);
    CHECK(model.canRemove);
}

TEST_CASE("applied points stay planned until the server has answered them all [ui][skills]")
{
    PlanPanel panel = Panel(12);
    panel.PickNode(1);
    panel.Add(2);
    CHECK(panel.Apply(kStart) == std::vector<RaiseRequest>{{300, 2}});
    CHECK(panel.Apply(kStart).empty());
    panel.Add(1);
    CHECK_FALSE(panel.MakeModel().canApply);

    panel.SetState(Header(11), {Node(1, 0, 1, 300, 1), Node(5, 0, 2, 304, 0, 300)}, kStart);
    PlanModel model = panel.MakeModel();
    CHECK(model.freePoints == "10");
    CHECK(model.cards[0].level == "2/20");
    CHECK_FALSE(model.canAdd);

    panel.SetState(Header(10), {Node(1, 0, 1, 300, 2), Node(5, 0, 2, 304, 0, 300)}, kStart);
    model = panel.MakeModel();
    CHECK(model.freePoints == "10");
    CHECK(model.planned == "0");
    CHECK(model.canAdd);
}

TEST_CASE("points the server does not answer are given back [ui][skills]")
{
    PlanPanel panel = Panel(12);
    panel.PickNode(1);
    panel.Add(2);
    panel.Apply(kStart);
    const std::vector<PlanNode> nodes = {Node(1, 0, 1, 300), Node(5, 0, 2, 304, 0, 300)};
    panel.SetState(Header(12), nodes, kStart + std::chrono::seconds(2));
    CHECK(panel.MakeModel().freePoints == "10");
    panel.SetState(Header(12), nodes, kStart + std::chrono::seconds(6));
    const PlanModel model = panel.MakeModel();
    CHECK(model.freePoints == "12");
    CHECK(model.canAdd);

    // The answer comes after all: the message goes.
    panel.SetState(Header(10), {Node(1, 0, 1, 300, 2), Node(5, 0, 2, 304, 0, 300)}, kStart + std::chrono::seconds(8));
    CHECK(panel.MakeModel().message != model.message);
    CHECK(panel.MakeModel().cards[0].level == "2/20");
}

TEST_CASE("a value ahead of the server's comes from a table that agrees with it [ui][skills]")
{
    PlanSkill skill = Skill(1);
    CHECK(ValueAt(skill, 0, 1) == 1.0f);
    CHECK(ValueAt(skill, 0, 4) == 4.0f);
    skill.value = 2.0f;
    skill.nextValue = 3.0f;
    CHECK(ValueAt(skill, 2, 2) == 2.0f);
    CHECK(ValueAt(skill, 2, 3) == 3.0f);
    CHECK(ValueAt(skill, 2, 5) == 5.0f);
    CHECK(ValueAt(skill, 2, 6) < 0.0f);
    skill.value = 7.0f;
    CHECK(ValueAt(skill, 2, 5) < 0.0f);

    skill.levelValues.clear();
    skill.firstValue = 9.0f;
    CHECK(ValueAt(skill, 0, 1) == 9.0f);
    CHECK(ValueAt(skill, 0, 2) < 0.0f);
}

TEST_CASE("lines go down a slot, across the last gap, or between neighbours [ui][skills]")
{
    Plan plan;
    plan.SetNodes({Node(1, 0, 1, 300), Node(9, 0, 3, 301, 0, 300)});
    CHECK(Kinds(MakeLinks(plan, 0)) == std::vector<std::string>{"cell02", "gap01", "gap02"});
    plan.SetNodes({Node(7, 2, 2, 481), Node(12, 3, 3, 485, 0, 481)});
    CHECK(Kinds(MakeLinks(plan, 0)) == std::vector<std::string>{"across22", "enter32", "leave22"});
    plan.SetNodes({Node(14, 1, 4, 487), Node(15, 2, 4, 488, 0, 487)});
    CHECK(Kinds(MakeLinks(plan, 0)) == std::vector<std::string>{"side14"});
    CHECK(MakeLinks(plan, 1).empty());
}
