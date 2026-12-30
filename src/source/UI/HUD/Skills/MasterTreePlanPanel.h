#pragma once

#include "UI/HUD/Skills/MasterTreePlan.h"
#include "UI/HUD/Skills/MasterTreePlanModel.h"

#include <chrono>
#include <string>
#include <vector>

namespace UI::Skills::MasterTree
{
// What the panel shows of a skill besides its place in the plan.
struct PlanSkill
{
    int index = 0; // PlanNode::index
    int magicIcon = 0;
    std::wstring name;
    std::wstring baseName;
    // The tooltip's effect, a printf format for the value unless the skill has none.
    std::wstring effect;
    bool hasValue = true;
    // The values the server sent for the skill's level and the next one, and the one of its first level.
    float value = 0.0f;
    float nextValue = 0.0f;
    float firstValue = 0.0f;
    // The values of all levels from level 1 (Data::Skills::MasterValueTables); empty when unknown.
    std::vector<float> levelValues;
};

struct PlanHeader
{
    std::wstring className;
    int masterLevel = 0;
    double experiencePercent = 0.0;
    int freePoints = 0;
    // The columns' names as formats for their points.
    std::vector<std::wstring> columns;

    bool operator==(const PlanHeader&) const = default;
};

// The master skill tree of a theme with the MasterTreePlan capability: the column and skill picked, the planned points
// and their way to the server. The window feeds it the character's state and sends what Apply() returns.
class PlanPanel
{
public:
    using Clock = std::chrono::steady_clock;

    // Another character: nothing picked or planned.
    void Reset();
    // Whether the skills given last are still those of `nodes`, so the window need not build them each frame.
    [[nodiscard]] bool HasSkillsOf(const std::vector<PlanNode>& nodes) const
    {
        return !m_skills.empty() && nodes == m_plan.Nodes();
    }
    void SetSkills(std::vector<PlanSkill> skills);
    void SetState(PlanHeader header, std::vector<PlanNode> nodes, Clock::time_point now);

    void PickColumn(int column);
    void PickNode(int index);
    void Add(int levels);
    void AddToOpening();
    void AddToMaximum();
    void RemoveLast();
    void Discard();
    // What to ask the server for; the points stay planned until it has answered.
    std::vector<RaiseRequest> Apply(Clock::time_point now);

    // Whether MakeModel() would differ from the last one made.
    [[nodiscard]] bool IsDirty() const
    {
        return m_dirty;
    }
    [[nodiscard]] PlanModel MakeModel();

private:
    enum class Notice
    {
        None,
        Applied,
        Unconfirmed,
    };

    void SyncApplying(int usedBefore, Clock::time_point now);
    void PickFirstNode();
    void Change();
    [[nodiscard]] const PlanSkill* FindSkill(int index) const;
    [[nodiscard]] std::wstring NameOf(int skill) const;
    [[nodiscard]] int PointsLeft() const;

    void FillHeader(PlanModel& model) const;
    void FillTree(PlanModel& model) const;
    void FillSkill(PlanModel& model) const;
    void FillFooter(PlanModel& model) const;
    [[nodiscard]] std::vector<PlanModel::Value> MakeValues(const PlanNode& node, const PlanSkill& skill) const;
    [[nodiscard]] std::vector<PlanModel::Requirement> MakeRequirements(const PlanNode& node,
                                                                       const PlanSkill& skill) const;

    Plan m_plan;
    PlanHeader m_header;
    std::vector<PlanSkill> m_skills;
    int m_column = 0;
    int m_picked = 0;
    bool m_applying = false;
    int m_applied = 0; // the points the last Apply() asked for
    int m_unconfirmed = 0;
    Clock::time_point m_lastProgress;
    Notice m_notice = Notice::None;
    bool m_dirty = true;
};

// The pieces of the lines between the skills of a column and the ones that require them.
[[nodiscard]] std::vector<PlanModel::Link> MakeLinks(const Plan& plan, int column);

// The value of the skill at `level`, or a negative one when it isn't known: the server only sends those of the
// current and the next level. The table counts only while it agrees with what the server sent.
[[nodiscard]] float ValueAt(const PlanSkill& skill, int currentLevel, int level);
} // namespace UI::Skills::MasterTree
