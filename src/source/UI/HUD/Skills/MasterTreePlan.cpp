#include "UI/HUD/Skills/MasterTreePlan.h"

#include <algorithm>
#include <numeric>
#include <utility>

namespace UI::Skills::MasterTree
{
void Plan::SetNodes(std::vector<PlanNode> nodes)
{
    std::vector<int> planned(nodes.size(), 0);
    for (size_t at = 0; at < nodes.size(); ++at)
    {
        const PlanNode* before = Find(nodes[at].index);
        if (before == nullptr || before->skill != nodes[at].skill)
        {
            continue;
        }
        const int gained = std::max(0, nodes[at].level - before->level);
        const int room = std::max(0, nodes[at].maxLevel - nodes[at].level);
        planned[at] = std::clamp(Planned(nodes[at].index) - gained, 0, room);
    }
    m_nodes = std::move(nodes);
    m_planned = std::move(planned);
}

const PlanNode* Plan::Find(int index) const
{
    const auto found =
        std::find_if(m_nodes.begin(), m_nodes.end(), [index](const PlanNode& node) { return node.index == index; });
    return found != m_nodes.end() ? &*found : nullptr;
}

const PlanNode* Plan::FindSkill(int skill) const
{
    const auto found =
        std::find_if(m_nodes.begin(), m_nodes.end(), [skill](const PlanNode& node) { return node.skill == skill; });
    return found != m_nodes.end() ? &*found : nullptr;
}

int Plan::Planned(int index) const
{
    const PlanNode* node = Find(index);
    return node != nullptr ? m_planned[static_cast<size_t>(node - m_nodes.data())] : 0;
}

int Plan::Level(const PlanNode& node) const
{
    return node.level + Planned(node.index);
}

int Plan::Used() const
{
    return std::accumulate(m_planned.begin(), m_planned.end(), 0);
}

int Plan::ColumnPoints(int column) const
{
    int points = 0;
    for (const PlanNode& node : m_nodes)
    {
        points += node.column == column ? Level(node) : 0;
    }
    return points;
}

int Plan::BestLevel(int column, int rank) const
{
    int best = 0;
    for (const PlanNode& node : m_nodes)
    {
        if (node.column == column && node.rank == rank)
        {
            best = std::max(best, Level(node));
        }
    }
    return best;
}

bool Plan::RankOpen(const PlanNode& node) const
{
    return node.rank <= 1 || BestLevel(node.column, node.rank - 1) >= kOpeningLevel;
}

bool Plan::BaseKnown(const PlanNode& node) const
{
    if (node.baseKnown || node.baseSkill == 0)
    {
        return true;
    }
    const PlanNode* base = FindSkill(node.baseSkill);
    return base != nullptr && Level(*base) > 0;
}

bool Plan::SkillReady(int requiredSkill) const
{
    const PlanNode* required = FindSkill(requiredSkill);
    return required != nullptr && Level(*required) >= kOpeningLevel;
}

bool Plan::RequirementsMet(const PlanNode& node) const
{
    return node.weaponWorn && BaseKnown(node) && RankOpen(node) &&
           std::all_of(node.requiredSkills.begin(), node.requiredSkills.end(),
                       [this](int skill) { return skill == 0 || SkillReady(skill); });
}

int Plan::Add(int index, int levels, int freePoints)
{
    const PlanNode* node = Find(index);
    if (node == nullptr || levels <= 0 || !RequirementsMet(*node))
    {
        return 0;
    }
    const int reach = std::min(freePoints - Used(), node->maxLevel - Level(*node));
    const int smallestStep = Level(*node) == 0 ? std::max(1, node->firstCost) : 1;
    const int added = std::min(std::max(levels, smallestStep), reach);
    if (added < smallestStep)
    {
        return 0;
    }
    m_planned[static_cast<size_t>(node - m_nodes.data())] += added;
    return added;
}

void Plan::RemoveLast(int index)
{
    const PlanNode* node = Find(index);
    if (node == nullptr || Planned(index) == 0)
    {
        return;
    }
    int& planned = m_planned[static_cast<size_t>(node - m_nodes.data())];
    const bool onlyFirstStep = node->level == 0 && planned <= node->firstCost;
    planned = onlyFirstStep ? 0 : planned - 1;
    DropUnreachable();
}

void Plan::DropUnreachable()
{
    for (bool changed = true; changed;)
    {
        changed = false;
        for (size_t at = 0; at < m_nodes.size(); ++at)
        {
            if (m_planned[at] > 0 && !RequirementsMet(m_nodes[at]))
            {
                m_planned[at] = 0;
                changed = true;
            }
        }
    }
}

void Plan::Clear()
{
    std::fill(m_planned.begin(), m_planned.end(), 0);
}

std::vector<RaiseRequest> Plan::Requests() const
{
    std::vector<const PlanNode*> waiting;
    for (const PlanNode& node : m_nodes)
    {
        if (Planned(node.index) > 0)
        {
            waiting.push_back(&node);
        }
    }
    std::stable_sort(waiting.begin(), waiting.end(),
                     [](const PlanNode* a, const PlanNode* b) { return a->rank < b->rank; });

    std::vector<RaiseRequest> requests;
    while (!waiting.empty())
    {
        const auto isWaiting = [&waiting](int skill)
        {
            return skill != 0 && std::any_of(waiting.begin(), waiting.end(),
                                             [skill](const PlanNode* node) { return node->skill == skill; });
        };
        auto next = std::find_if(waiting.begin(), waiting.end(),
                                 [&isWaiting](const PlanNode* node)
                                 {
                                     return !isWaiting(node->baseSkill) && !isWaiting(node->requiredSkills[0]) &&
                                            !isWaiting(node->requiredSkills[1]);
                                 });
        if (next == waiting.end())
        {
            next = waiting.begin(); // the data has a circle: the server decides
        }
        const PlanNode& node = **next;
        const int planned = Planned(node.index);
        const int firstStep = node.level == 0 ? std::max(1, node.firstCost) : 1;
        requests.push_back({node.skill, 1 + planned - firstStep});
        waiting.erase(next);
    }
    return requests;
}
} // namespace UI::Skills::MasterTree
