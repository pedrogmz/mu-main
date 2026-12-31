#include "stdafx.h"

#include "UI/HUD/Skills/MasterTreePlanModel.h"

#include <RmlUi/Core/DataModelHandle.h>

namespace UI::Skills::MasterTree
{
namespace
{
void BindTree(Rml::DataModelConstructor& constructor)
{
    auto branch = constructor.RegisterStruct<PlanModel::Branch>();
    branch.RegisterMember("text", &PlanModel::Branch::text);
    branch.RegisterMember("selected", &PlanModel::Branch::selected);
    constructor.RegisterArray<std::vector<PlanModel::Branch>>();

    auto card = constructor.RegisterStruct<PlanModel::Card>();
    card.RegisterMember("id", &PlanModel::Card::id);
    card.RegisterMember("slot", &PlanModel::Card::slot);
    card.RegisterMember("rank", &PlanModel::Card::rank);
    card.RegisterMember("icon", &PlanModel::Card::icon);
    card.RegisterMember("name", &PlanModel::Card::name);
    card.RegisterMember("level", &PlanModel::Card::level);
    card.RegisterMember("reached", &PlanModel::Card::reached);
    card.RegisterMember("planned", &PlanModel::Card::planned);
    card.RegisterMember("opening", &PlanModel::Card::opening);
    card.RegisterMember("has_plan", &PlanModel::Card::hasPlan);
    card.RegisterMember("learned", &PlanModel::Card::learned);
    card.RegisterMember("locked", &PlanModel::Card::locked);
    card.RegisterMember("selected", &PlanModel::Card::selected);
    constructor.RegisterArray<std::vector<PlanModel::Card>>();

    auto link = constructor.RegisterStruct<PlanModel::Link>();
    link.RegisterMember("kind", &PlanModel::Link::kind);
    link.RegisterMember("slot", &PlanModel::Link::slot);
    link.RegisterMember("rank", &PlanModel::Link::rank);
    link.RegisterMember("met", &PlanModel::Link::met);
    constructor.RegisterArray<std::vector<PlanModel::Link>>();
}

void BindSkill(Rml::DataModelConstructor& constructor)
{
    auto value = constructor.RegisterStruct<PlanModel::Value>();
    value.RegisterMember("label", &PlanModel::Value::label);
    value.RegisterMember("value", &PlanModel::Value::value);
    value.RegisterMember("planned", &PlanModel::Value::planned);
    constructor.RegisterArray<std::vector<PlanModel::Value>>();

    auto requirement = constructor.RegisterStruct<PlanModel::Requirement>();
    requirement.RegisterMember("text", &PlanModel::Requirement::text);
    requirement.RegisterMember("met", &PlanModel::Requirement::met);
    constructor.RegisterArray<std::vector<PlanModel::Requirement>>();
}
} // namespace

void BindPlanModel(Rml::DataModelConstructor& constructor, PlanModel& model)
{
    BindTree(constructor);
    BindSkill(constructor);
    constructor.RegisterArray<std::vector<Rml::String>>();

    auto plan = constructor.RegisterStruct<PlanModel>();
    plan.RegisterMember("title", &PlanModel::title);
    plan.RegisterMember("class_name", &PlanModel::className);
    plan.RegisterMember("master_level", &PlanModel::masterLevel);
    plan.RegisterMember("experience", &PlanModel::experience);
    plan.RegisterMember("experience_share", &PlanModel::experienceShare);
    plan.RegisterMember("free_label", &PlanModel::freeLabel);
    plan.RegisterMember("free_points", &PlanModel::freePoints);
    plan.RegisterMember("branches", &PlanModel::branches);
    plan.RegisterMember("ranks", &PlanModel::ranks);
    plan.RegisterMember("cards", &PlanModel::cards);
    plan.RegisterMember("links", &PlanModel::links);
    plan.RegisterMember("has_skill", &PlanModel::hasSkill);
    plan.RegisterMember("skill_locked", &PlanModel::skillLocked);
    plan.RegisterMember("icon", &PlanModel::icon);
    plan.RegisterMember("name", &PlanModel::name);
    plan.RegisterMember("place", &PlanModel::place);
    plan.RegisterMember("effect", &PlanModel::effect);
    plan.RegisterMember("values", &PlanModel::values);
    plan.RegisterMember("requirements", &PlanModel::requirements);
    plan.RegisterMember("planned", &PlanModel::planned);
    plan.RegisterMember("can_add", &PlanModel::canAdd);
    plan.RegisterMember("can_remove", &PlanModel::canRemove);
    plan.RegisterMember("opening_label", &PlanModel::openingLabel);
    plan.RegisterMember("can_reach_opening", &PlanModel::canReachOpening);
    plan.RegisterMember("maximum_label", &PlanModel::maximumLabel);
    plan.RegisterMember("message", &PlanModel::message);
    plan.RegisterMember("discard_label", &PlanModel::discardLabel);
    plan.RegisterMember("apply_label", &PlanModel::applyLabel);
    plan.RegisterMember("can_apply", &PlanModel::canApply);
    constructor.Bind("plan", &model);
}
} // namespace UI::Skills::MasterTree
