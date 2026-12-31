#pragma once

#include "UI/Events/OxQuizPanelRmlModel.h"
#include "UI/RmlBridge/RmlThemedView.h"

namespace UI::Events
{
// The question of the running OX event, its countdown and the two answers, over the world. It takes no pointer events.
// The state which the server sent fills it (GameLogic::OxQuiz::Received()).
class OxQuizPanel
{
public:
    // Once a frame while the main scene draws its labels.
    void Sync(bool visible);
    void Hide();
    void Release();

private:
    static void BindModel(Rml::DataModelConstructor& c, OxQuizPanelRmlModel& model);

    UI::RmlBridge::ThemedView<OxQuizPanelRmlModel> m_view{"ox_quiz", BindModel, {{"Data/Interface/RmlUi/ox_quiz.rml"}}};
};
} // namespace UI::Events
