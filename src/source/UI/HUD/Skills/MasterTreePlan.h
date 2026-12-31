#pragma once

#include <array>
#include <vector>

// The master level points the player hands out in the master skill tree before spending them, free of any game state
// so it can be unit-tested. Points stay planned until the server has raised the skills by them.
namespace UI::Skills::MasterTree
{
// The level a skill needs to open the next rank of its column and the skills that require it.
inline constexpr int kOpeningLevel = 10;

struct PlanNode
{
    int index = 0; // the tree's own number of the node
    int column = 0;
    int slot = 0;
    int rank = 1;
    int skill = 0;
    int level = 0;
    int maxLevel = 0;
    // The points the first level costs; they raise the skill by as many levels. Every further level costs one.
    int firstCost = 1;
    std::array<int, 2> requiredSkills{}; // 0 for none
    // The skill this one builds on, 0 for none, and whether the character knows it.
    int baseSkill = 0;
    bool baseKnown = true;
    bool weaponWorn = true;

    bool operator==(const PlanNode&) const = default;
};

// How often the server has to be asked to raise a skill.
struct RaiseRequest
{
    int skill = 0;
    int times = 0;

    bool operator==(const RaiseRequest&) const = default;
};

class Plan
{
public:
    // The tree as the server last sent it. Levels gained since the previous call come off the planned ones.
    void SetNodes(std::vector<PlanNode> nodes);

    [[nodiscard]] const std::vector<PlanNode>& Nodes() const
    {
        return m_nodes;
    }
    [[nodiscard]] const PlanNode* Find(int index) const;
    [[nodiscard]] const PlanNode* FindSkill(int skill) const;

    [[nodiscard]] int Planned(int index) const;
    // The level the node has with its planned points.
    [[nodiscard]] int Level(const PlanNode& node) const;
    // All planned points.
    [[nodiscard]] int Used() const;
    // The points in a column, the planned ones included.
    [[nodiscard]] int ColumnPoints(int column) const;

    // The highest level in a rank of a column.
    [[nodiscard]] int BestLevel(int column, int rank) const;
    [[nodiscard]] bool RankOpen(const PlanNode& node) const;
    [[nodiscard]] bool BaseKnown(const PlanNode& node) const;
    [[nodiscard]] bool SkillReady(int requiredSkill) const;
    [[nodiscard]] bool RequirementsMet(const PlanNode& node) const;

    // Plans up to `levels` more for the node, as far as its highest level and `freePoints` (the points the character
    // has, planned ones included) allow. Returns the levels added.
    int Add(int index, int levels, int freePoints);
    // Takes the last planned step back, and with it every plan that depended on it.
    void RemoveLast(int index);
    void Clear();

    // What to ask the server for, each skill after the ones it needs.
    [[nodiscard]] std::vector<RaiseRequest> Requests() const;

private:
    void DropUnreachable();

    std::vector<PlanNode> m_nodes;
    std::vector<int> m_planned; // beside m_nodes
};
} // namespace UI::Skills::MasterTree
