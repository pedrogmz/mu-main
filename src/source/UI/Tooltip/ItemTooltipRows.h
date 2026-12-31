#pragma once

#include "Engine/Object/ZzzInventory.h"

#include <string>
#include <string_view>
#include <vector>

// The item information tooltip in sections, for a theme with the ItemTooltip capability: from the lines every theme
// shows (BuildItemTooltipLines) to the rows of item_tooltip.rml. Free of RmlUi, so it can be tested on its own.
namespace UI::Items::Tooltip
{
// A piece of a row's text and its look: the stylesheet's `tone-<tone>`, and `role-<role>` for its place in the row.
struct Span
{
    std::wstring text;
    std::string_view tone;
    std::string_view role;
    // A fact's value, on one line with its text: "Defense" and "158"; empty in the other spans.
    std::wstring value;
    std::string_view valueTone;

    bool operator==(const Span&) const = default;
};

// The row's look: the stylesheet's `row-<kind>`.
struct Row
{
    std::string_view kind;
    std::vector<Span> spans;

    bool operator==(const Row&) const = default;
};

namespace RowKind
{
constexpr std::string_view Name = "name";
constexpr std::string_view Facts = "facts";     // centred pieces: stats, requirements, classes, the price
constexpr std::string_view Text = "text";       // a centred line of a description
constexpr std::string_view Gap = "gap";         // a blank line between two of them
constexpr std::string_view Cut = "cut";         // the line under the item's own values
constexpr std::string_view Section = "section"; // a section's title
constexpr std::string_view Option = "option";   // a text and its value at the right
constexpr std::string_view Note = "note";       // a running text from the left
} // namespace RowKind

struct Content
{
    std::vector<ItemTooltipLine> lines;
    std::vector<ItemTooltipClass> classes;
    // The name of the item's ancient set; empty without one.
    std::wstring setName;

    bool operator==(const Content&) const = default;
};

// `joinInactive` puts the set's options that are not active into one running text.
std::vector<Row> BuildRows(const Content& content, bool joinInactive);
} // namespace UI::Items::Tooltip
