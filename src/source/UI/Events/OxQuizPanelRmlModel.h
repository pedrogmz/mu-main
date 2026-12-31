#pragma once

#include <RmlUi/Core/Types.h>

namespace UI::Events
{
// The running OX event (ox_quiz.rml). The theme places and colours it.
struct OxQuizPanelRmlModel
{
    Rml::String round;   // "Question 3 / 10", empty before the first one
    Rml::String players; // "Players left: 12"
    Rml::String text;    // the statement, or what to do before the first one
    Rml::String status;  // what the hero has to do, or how the answer went
    Rml::String trueText;
    Rml::String falseText;
    Rml::String side;    // the field the hero stands on: "o", "x" or empty
    Rml::String answer;  // the right field, once it is known: "o", "x" or empty
    Rml::String outcome; // of the hero's answer: "right", "wrong" or empty
    int seconds = 0;
    bool imminent = false; // the last seconds to answer
    bool touch = false;    // the touch controls share the top edge with it
};
} // namespace UI::Events
