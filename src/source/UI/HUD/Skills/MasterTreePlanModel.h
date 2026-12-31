#pragma once

#include <RmlUi/Core/Types.h>

#include <vector>

namespace Rml
{
class DataModelConstructor;
}

namespace UI::Skills::MasterTree
{
// What a theme with the MasterTreePlan capability (UI/RmlBridge/RmlTheme.h) shows in the master skill tree: one
// column at a time as named cards, the picked skill beside them, and the points planned. The document reads it as
// `plan`. Slots, ranks and link kinds are places in the tree's grid; the theme turns them into positions.
struct PlanModel
{
    struct Branch
    {
        Rml::String text;
        bool selected = false;
    };
    struct Card
    {
        int id = 0;
        int slot = 0;
        int rank = 1;
        Rml::String icon; // decorator value
        Rml::String name;
        Rml::String level;
        // Shares of the highest level, as CSS percentages: reached, planned, and the level that opens the next rank.
        Rml::String reached;
        Rml::String planned;
        Rml::String opening;
        bool hasPlan = false;
        bool learned = false;
        bool locked = false;
        bool selected = false;
    };
    // A piece of the line between a skill and one that requires it: "gap" below a rank, "cell" through an empty
    // place, "enter" and "leave" the halves of a gap, "across" to the next slot inside a gap, "side" between two
    // neighbours of one rank.
    struct Link
    {
        Rml::String kind;
        int slot = 0;
        int rank = 1;
        bool met = false;
    };
    struct Value
    {
        Rml::String label;
        Rml::String value;
        bool planned = false;
    };
    struct Requirement
    {
        Rml::String text;
        bool met = false;
    };

    Rml::String title;
    Rml::String className;
    Rml::String masterLevel;
    Rml::String experience;
    Rml::String experienceShare; // CSS percentage
    Rml::String freeLabel;
    Rml::String freePoints;
    std::vector<Branch> branches;
    std::vector<Rml::String> ranks;
    std::vector<Card> cards;
    std::vector<Link> links;

    // The picked skill.
    bool hasSkill = false;
    bool skillLocked = false;
    Rml::String icon;
    Rml::String name;
    Rml::String place;
    Rml::String effect;
    std::vector<Value> values;
    std::vector<Requirement> requirements;
    Rml::String planned;
    bool canAdd = false;
    bool canRemove = false;
    Rml::String openingLabel;
    bool canReachOpening = false;
    Rml::String maximumLabel;

    Rml::String message;
    Rml::String discardLabel;
    Rml::String applyLabel;
    bool canApply = false;
};

void BindPlanModel(Rml::DataModelConstructor& constructor, PlanModel& model);
} // namespace UI::Skills::MasterTree
