#include "stdafx.h"

#include "UI/HUD/Skills/MasterTreePlanPanel.h"

#include "Core/Utilities/StringUtils.h"
#include "I18N/All.h"
#include "UI/HUD/Skills/MasterSkillTreeLayout.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace UI::Skills::MasterTree
{
namespace
{
constexpr auto kAnswerTimeout = std::chrono::seconds(5);
constexpr float kUnknownValue = -1.0f;
// The tables are rounded to two decimals.
constexpr float kValueTolerance = 0.011f;
constexpr float kRelativeTolerance = 0.001f;
constexpr const wchar_t* kRankNames[] = {L"I", L"II", L"III", L"IV", L"V", L"VI", L"VII", L"VIII", L"IX", L"X"};
// The ranks the grid labels.
constexpr int kShownRanks = 5;

template <typename... Args> Rml::String Format(const wchar_t* format, Args... args)
{
    wchar_t buffer[512] = {};
    mu_swprintf(buffer, format, args...);
    return StringUtils::WideToNarrow(buffer);
}

const wchar_t* RankName(int rank)
{
    const int last = static_cast<int>(std::size(kRankNames));
    return kRankNames[std::clamp(rank, 1, last) - 1];
}

Rml::String Share(double part, double whole)
{
    const double percent = whole > 0 ? std::clamp(part / whole * 100.0, 0.0, 100.0) : 0.0;
    return Format(L"%.1f%%", percent);
}

bool Agrees(float table, float server)
{
    return std::fabs(table - server) <= kValueTolerance + std::fabs(server) * kRelativeTolerance;
}

// The tooltip breaks its lines at '#'; the panel wraps the text itself.
std::wstring EffectText(const PlanSkill& skill, float value)
{
    wchar_t buffer[512] = {};
    if (skill.hasValue)
    {
        mu_swprintf(buffer, skill.effect.c_str(), value);
    }
    else
    {
        mu_swprintf(buffer, skill.effect.c_str());
    }
    std::wstring text = buffer;
    std::replace(text.begin(), text.end(), L'#', L' ');
    return text;
}

Rml::String ValueText(float value)
{
    return Format(L"%.2f", value);
}

void AddVertical(std::vector<PlanModel::Link>& links, int slot, int fromRank, int toRank, bool met)
{
    for (int rank = fromRank; rank < toRank; ++rank)
    {
        links.push_back({"gap", slot, rank, met});
        if (rank + 1 < toRank)
        {
            links.push_back({"cell", slot, rank + 1, met});
        }
    }
}

void AddLink(std::vector<PlanModel::Link>& links, const PlanNode& from, const PlanNode& to, bool met)
{
    const auto [left, right] = std::minmax(from.slot, to.slot);
    if (from.rank == to.rank)
    {
        for (int slot = left; slot < right; ++slot)
        {
            links.push_back({"side", slot, from.rank, met});
        }
        return;
    }
    if (from.slot == to.slot)
    {
        AddVertical(links, from.slot, from.rank, to.rank, met);
        return;
    }
    // Down the first skill's slot, and across to the other one just above it.
    const int lastGap = to.rank - 1;
    AddVertical(links, from.slot, from.rank, lastGap, met);
    if (from.rank < lastGap)
    {
        links.push_back({"cell", from.slot, lastGap, met});
    }
    links.push_back({"leave", from.slot, lastGap, met});
    for (int slot = left; slot < right; ++slot)
    {
        links.push_back({"across", slot, lastGap, met});
    }
    links.push_back({"enter", to.slot, lastGap, met});
}
} // namespace

std::vector<PlanModel::Link> MakeLinks(const Plan& plan, int column)
{
    std::vector<PlanModel::Link> links;
    for (const PlanNode& node : plan.Nodes())
    {
        if (node.column != column)
        {
            continue;
        }
        for (const int skill : node.requiredSkills)
        {
            const PlanNode* required = skill != 0 ? plan.FindSkill(skill) : nullptr;
            if (required != nullptr && required->column == column)
            {
                AddLink(links, *required, node, plan.SkillReady(skill));
            }
        }
    }
    // The lines of open ways lie over the others.
    std::stable_partition(links.begin(), links.end(), [](const PlanModel::Link& link) { return !link.met; });
    return links;
}

float ValueAt(const PlanSkill& skill, int currentLevel, int level)
{
    const int tableLevels = static_cast<int>(skill.levelValues.size());
    const auto fromTable = [&skill, tableLevels](int at)
    { return at >= 1 && at <= tableLevels ? skill.levelValues[static_cast<size_t>(at - 1)] : kUnknownValue; };
    if (currentLevel == 0)
    {
        const float value = fromTable(level);
        return value < 0.0f && level == 1 ? skill.firstValue : value;
    }
    if (level == currentLevel)
    {
        return skill.value;
    }
    if (level == currentLevel + 1)
    {
        return skill.nextValue;
    }
    return Agrees(fromTable(currentLevel), skill.value) ? fromTable(level) : kUnknownValue;
}

void PlanPanel::Reset()
{
    *this = PlanPanel();
}

void PlanPanel::SetSkills(std::vector<PlanSkill> skills)
{
    m_skills = std::move(skills);
    m_dirty = true;
}

void PlanPanel::SetState(PlanHeader header, std::vector<PlanNode> nodes, Clock::time_point now)
{
    const int usedBefore = m_plan.Used();
    if (nodes != m_plan.Nodes())
    {
        m_plan.SetNodes(std::move(nodes));
        m_dirty = true;
        // A late answer after all: the levels show it.
        m_notice = m_notice == Notice::Unconfirmed ? Notice::None : m_notice;
    }
    if (header != m_header)
    {
        m_header = std::move(header);
        m_dirty = true;
    }
    if (m_plan.Find(m_picked) == nullptr)
    {
        PickFirstNode();
    }
    SyncApplying(usedBefore, now);
}

void PlanPanel::SyncApplying(int usedBefore, Clock::time_point now)
{
    if (!m_applying)
    {
        return;
    }
    const int waiting = m_plan.Used();
    if (waiting != usedBefore)
    {
        m_lastProgress = now;
    }
    if (waiting != 0 && now - m_lastProgress < kAnswerTimeout)
    {
        return;
    }
    m_applying = false;
    m_unconfirmed = waiting;
    m_notice = waiting == 0 ? Notice::Applied : Notice::Unconfirmed;
    m_plan.Clear();
    m_dirty = true;
}

void PlanPanel::PickFirstNode()
{
    const std::vector<PlanNode>& nodes = m_plan.Nodes();
    const auto first =
        std::find_if(nodes.begin(), nodes.end(), [this](const PlanNode& node) { return node.column == m_column; });
    m_picked = first != nodes.end() ? first->index : 0;
    m_dirty = true;
}

void PlanPanel::PickColumn(int column)
{
    if (column < 0 || column >= kColumnCount || column == m_column)
    {
        return;
    }
    m_column = column;
    PickFirstNode();
}

void PlanPanel::PickNode(int index)
{
    if (m_plan.Find(index) == nullptr)
    {
        return;
    }
    m_picked = index;
    m_dirty = true;
}

void PlanPanel::Change()
{
    m_notice = Notice::None;
    m_dirty = true;
}

void PlanPanel::Add(int levels)
{
    if (m_applying)
    {
        return;
    }
    m_plan.Add(m_picked, levels, m_header.freePoints);
    Change();
}

void PlanPanel::AddToOpening()
{
    if (const PlanNode* node = m_plan.Find(m_picked))
    {
        Add(kOpeningLevel - m_plan.Level(*node));
    }
}

void PlanPanel::AddToMaximum()
{
    if (const PlanNode* node = m_plan.Find(m_picked))
    {
        Add(node->maxLevel - m_plan.Level(*node));
    }
}

void PlanPanel::RemoveLast()
{
    if (m_applying)
    {
        return;
    }
    m_plan.RemoveLast(m_picked);
    Change();
}

void PlanPanel::Discard()
{
    if (m_applying)
    {
        return;
    }
    m_plan.Clear();
    Change();
}

std::vector<RaiseRequest> PlanPanel::Apply(Clock::time_point now)
{
    if (m_applying || m_plan.Used() == 0)
    {
        return {};
    }
    m_applying = true;
    m_applied = m_plan.Used();
    m_lastProgress = now;
    Change();
    return m_plan.Requests();
}

const PlanSkill* PlanPanel::FindSkill(int index) const
{
    const auto found = std::find_if(m_skills.begin(), m_skills.end(), [index](const PlanSkill& skill)
                                    { return skill.index == index; });
    return found != m_skills.end() ? &*found : nullptr;
}

std::wstring PlanPanel::NameOf(int skill) const
{
    const PlanNode* node = m_plan.FindSkill(skill);
    const PlanSkill* shown = node != nullptr ? FindSkill(node->index) : nullptr;
    return shown != nullptr ? shown->name : L"";
}

int PlanPanel::PointsLeft() const
{
    return std::max(0, m_header.freePoints - m_plan.Used());
}

PlanModel PlanPanel::MakeModel()
{
    m_dirty = false;
    PlanModel model;
    FillHeader(model);
    FillTree(model);
    FillSkill(model);
    FillFooter(model);
    return model;
}

void PlanPanel::FillHeader(PlanModel& model) const
{
    model.title = StringUtils::WideToNarrow(I18N::Game::MasterTreeTitle);
    model.className = StringUtils::WideToNarrow(m_header.className.c_str());
    model.masterLevel = Format(I18N::Game::MasterLevelD, m_header.masterLevel);
    model.experience = Format(I18N::Game::MasterTreeExperience, std::max(0.0, m_header.experiencePercent));
    model.experienceShare = Share(m_header.experiencePercent, 100.0);
    model.freeLabel = StringUtils::WideToNarrow(I18N::Game::MasterTreeFreePoints);
    model.freePoints = std::to_string(PointsLeft());
    for (int column = 0; column < static_cast<int>(m_header.columns.size()); ++column)
    {
        model.branches.push_back({Format(m_header.columns[static_cast<size_t>(column)].c_str(),
                                         m_plan.ColumnPoints(column)),
                                  column == m_column});
    }
    for (int rank = 1; rank <= kShownRanks; ++rank)
    {
        model.ranks.push_back(Format(I18N::Game::MasterTreeRank, RankName(rank)));
    }
}

void PlanPanel::FillTree(PlanModel& model) const
{
    for (const PlanNode& node : m_plan.Nodes())
    {
        const PlanSkill* skill = FindSkill(node.index);
        if (node.column != m_column || skill == nullptr)
        {
            continue;
        }
        const bool open = m_plan.RequirementsMet(node);
        const int level = m_plan.Level(node);
        PlanModel::Card card;
        card.id = node.index;
        card.slot = node.slot;
        card.rank = node.rank;
        card.icon = "image(" + IconSpriteName(skill->magicIcon, open || level > 0) + ")";
        card.name = StringUtils::WideToNarrow(skill->name.c_str());
        card.level = std::to_string(level) + "/" + std::to_string(node.maxLevel);
        card.reached = Share(node.level, node.maxLevel);
        card.planned = Share(level - node.level, node.maxLevel);
        card.opening = Share(kOpeningLevel, node.maxLevel);
        card.hasPlan = level > node.level;
        card.learned = level > 0;
        card.locked = !open && level == 0;
        card.selected = node.index == m_picked;
        model.cards.push_back(std::move(card));
    }
    model.links = MakeLinks(m_plan, m_column);
}

void PlanPanel::FillSkill(PlanModel& model) const
{
    const PlanNode* node = m_plan.Find(m_picked);
    const PlanSkill* skill = FindSkill(m_picked);
    if (node == nullptr || skill == nullptr)
    {
        return;
    }
    const bool open = m_plan.RequirementsMet(*node);
    const int level = m_plan.Level(*node);
    const float shown = ValueAt(*skill, node->level, std::max(1, level));
    const bool raisable = open && !m_applying && level < node->maxLevel &&
                          PointsLeft() >= (level == 0 ? std::max(1, node->firstCost) : 1);

    model.hasSkill = true;
    model.skillLocked = !open && level == 0;
    model.icon = "image(" + IconSpriteName(skill->magicIcon, !model.skillLocked) + ")";
    model.name = StringUtils::WideToNarrow(skill->name.c_str());
    model.place = model.ranks[static_cast<size_t>(std::clamp(node->rank, 1, kShownRanks) - 1)];
    // Without a known value for the planned level, the text keeps the one of the level reached.
    const float effectValue = shown >= 0.0f ? shown : ValueAt(*skill, node->level, std::max(1, node->level));
    model.effect = StringUtils::WideToNarrow(EffectText(*skill, effectValue).c_str());
    model.values = MakeValues(*node, *skill);
    model.requirements = MakeRequirements(*node, *skill);
    model.planned = (level > node->level ? "+" : "") + std::to_string(level - node->level);
    model.canAdd = raisable;
    model.canRemove = !m_applying && level > node->level;
    model.openingLabel = Format(I18N::Game::MasterTreeUpTo, kOpeningLevel);
    model.canReachOpening = raisable && level < kOpeningLevel;
    model.maximumLabel = StringUtils::WideToNarrow(I18N::Game::MasterTreeToMaximum);
}

std::vector<PlanModel::Value> PlanPanel::MakeValues(const PlanNode& node, const PlanSkill& skill) const
{
    const int level = m_plan.Level(node);
    const bool planned = level > node.level;
    std::vector<PlanModel::Value> values;
    values.push_back({StringUtils::WideToNarrow(I18N::Game::MasterTreeLevel),
                      planned ? Format(L"%d \x2192 %d / %d", node.level, level, node.maxLevel)
                              : Format(L"%d / %d", level, node.maxLevel),
                      planned});
    if (!skill.hasValue)
    {
        return values;
    }
    const auto addValue = [&](const wchar_t* label, int at, bool isPlanned)
    {
        const float value = ValueAt(skill, node.level, at);
        if (value >= 0.0f)
        {
            values.push_back({StringUtils::WideToNarrow(label), ValueText(value), isPlanned});
        }
    };
    if (node.level > 0)
    {
        addValue(I18N::Game::MasterTreeNow, node.level, false);
    }
    if (planned)
    {
        addValue(I18N::Game::MasterTreeWithPlan, level, true);
    }
    if (level < node.maxLevel)
    {
        addValue(level == 0 ? I18N::Game::MasterTreeFirstLevel : I18N::Game::MasterTreeNextLevel, level + 1, false);
    }
    return values;
}

std::vector<PlanModel::Requirement> PlanPanel::MakeRequirements(const PlanNode& node, const PlanSkill& skill) const
{
    std::vector<PlanModel::Requirement> requirements;
    // A base skill that is in the tree is among the required ones.
    if (!skill.baseName.empty() && m_plan.FindSkill(node.baseSkill) == nullptr)
    {
        const bool known = m_plan.BaseKnown(node);
        requirements.push_back(
            {Format(known ? I18N::Game::MasterTreeKnows : I18N::Game::MasterTreeLearn, skill.baseName.c_str()), known});
    }
    if (!node.weaponWorn)
    {
        requirements.push_back({StringUtils::WideToNarrow(I18N::Game::MasterTreeWeapon), false});
    }
    if (node.rank > 1)
    {
        requirements.push_back({Format(I18N::Game::MasterTreeRankRequired, RankName(node.rank - 1), kOpeningLevel,
                                       m_plan.BestLevel(node.column, node.rank - 1)),
                                m_plan.RankOpen(node)});
    }
    if (node.level == 0 && node.firstCost > 1)
    {
        requirements.push_back({Format(I18N::Game::MasterTreeFirstCost, node.firstCost),
                                m_plan.Level(node) > 0 || PointsLeft() >= node.firstCost});
    }
    for (const int required : node.requiredSkills)
    {
        const PlanNode* other = required != 0 ? m_plan.FindSkill(required) : nullptr;
        if (other != nullptr)
        {
            requirements.push_back({Format(I18N::Game::MasterTreeSkillRequired, NameOf(required).c_str(),
                                           kOpeningLevel, m_plan.Level(*other)),
                                    m_plan.SkillReady(required)});
        }
    }
    return requirements;
}

void PlanPanel::FillFooter(PlanModel& model) const
{
    const int used = m_plan.Used();
    model.discardLabel = StringUtils::WideToNarrow(I18N::Game::MasterTreeDiscard);
    model.applyLabel = StringUtils::WideToNarrow(I18N::Game::MasterTreeApply);
    model.canApply = used > 0 && !m_applying;
    if (m_applying)
    {
        model.message = StringUtils::WideToNarrow(I18N::Game::MasterTreeApplying);
    }
    else if (used > 0)
    {
        model.message = Format(I18N::Game::MasterTreeSpending, used);
    }
    else if (m_notice == Notice::Applied)
    {
        model.message = Format(I18N::Game::MasterTreeApplied, m_applied);
    }
    else if (m_notice == Notice::Unconfirmed)
    {
        model.message = Format(I18N::Game::MasterTreeUnconfirmed, m_unconfirmed);
    }
    else
    {
        model.message = StringUtils::WideToNarrow(I18N::Game::MasterTreeHint);
    }
}
} // namespace UI::Skills::MasterTree
