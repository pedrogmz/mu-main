#pragma once

#include "GameLogic/Events/OxQuizState.h"

// What the network tells the windows of the OX event.
namespace UI::OxQuiz
{
// Opens the registration window of the Arena Guard.
void OpenRegistration(const GameLogic::OxQuiz::Registration& registration);
} // namespace UI::OxQuiz
