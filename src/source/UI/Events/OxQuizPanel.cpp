#include "stdafx.h"

#include "UI/Events/OxQuizPanel.h"

#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzCharacter.h"
#include "GameLogic/Events/OxQuizState.h"
#include "I18N/All.h"
#include "UI/Core/UiExtension.h"
#include "UI/Events/EventPreview.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "World/MapInfra/MapManager.h"

#include <optional>

namespace
{
using GameLogic::OxQuiz::Phase;
using GameLogic::OxQuiz::Progress;
using GameLogic::OxQuiz::State;

constexpr int kImminentSeconds = 5;
constexpr std::size_t kTextLength = 128;

Rml::String Narrow(const wchar_t* text)
{
    return StringUtils::WideToNarrow(text);
}

template <typename... Args>
Rml::String Format(const wchar_t* format, Args... args)
{
    wchar_t text[kTextLength] = {};
    mu_swprintf(text, format, args...);
    return Narrow(text);
}

const char* FieldName(std::optional<bool> answer)
{
    if (!answer)
        return "";
    return *answer ? "o" : "x";
}

const wchar_t* StatusText(const State& state, bool hasJustFailed)
{
    if (hasJustFailed)
        return I18N::Game::OxQuizWrong;
    if (!state.isContestant)
        return I18N::Game::OxQuizWatching;
    return state.phase == Phase::Answer ? I18N::Game::OxQuizRight : I18N::Game::OxQuizChoose;
}

const char* OutcomeName(const State& state, bool hasJustFailed)
{
    if (hasJustFailed)
        return "wrong";
    return state.phase == Phase::Answer && state.isContestant ? "right" : "";
}

bool IsPreviewed()
{
    using UI::EventPreview::Event;
    return UI::EventPreview::IsShowing(Event::OxQuestion) || UI::EventPreview::IsShowing(Event::OxAnswer);
}
} // namespace

namespace UI::Events
{
void OxQuizPanel::BindModel(Rml::DataModelConstructor& c, OxQuizPanelRmlModel& model)
{
    c.Bind("round", &model.round);
    c.Bind("players", &model.players);
    c.Bind("text", &model.text);
    c.Bind("status", &model.status);
    c.Bind("true_text", &model.trueText);
    c.Bind("false_text", &model.falseText);
    c.Bind("side", &model.side);
    c.Bind("answer", &model.answer);
    c.Bind("outcome", &model.outcome);
    c.Bind("seconds", &model.seconds);
    c.Bind("imminent", &model.imminent);
    c.Bind("touch", &model.touch);
}

void OxQuizPanel::Sync(bool visible)
{
    Progress& progress = GameLogic::OxQuiz::Received();
    if (progress.Current() && gMapManager.WorldActive != WD_6STADIUM && !IsPreviewed())
    {
        // Who leaves the map is out. Nothing may be left for a later visit.
        progress.Clear();
    }

    if (!visible || !progress.Current() || Hero == nullptr)
    {
        Hide();
        return;
    }

    m_view.Ensure();
    if (m_view.Document() == nullptr)
        return;

    const State& state = *progress.Current();
    const bool failed = progress.HasJustFailed();
    const int seconds = progress.SecondsLeft(GetTickCount64());
    std::optional<bool> side;
    if (state.isContestant && state.phase == Phase::Question)
        side = GameLogic::OxQuiz::AnswerAt(Hero->PositionX, Hero->PositionY);
    std::optional<bool> answer;
    if (state.phase == Phase::Answer)
        answer = state.isAnswerTrue;

    auto& binder = m_view.Binder();
    SyncField(binder, &OxQuizPanelRmlModel::round, "round",
              state.round > 0 ? Format(I18N::Game::OxQuizRound, state.round, state.roundCount)
                              : Narrow(I18N::Game::OxQuizTitle));
    SyncField(binder, &OxQuizPanelRmlModel::players, "players",
              Format(I18N::Game::OxQuizPlayersLeft, state.remainingPlayers));
    SyncField(binder, &OxQuizPanelRmlModel::text, "text",
              state.phase == Phase::Starting ? Narrow(I18N::Game::OxQuizIntroduction) : Rml::String(state.question));
    SyncField(binder, &OxQuizPanelRmlModel::status, "status", Narrow(StatusText(state, failed)));
    SyncField(binder, &OxQuizPanelRmlModel::trueText, "true_text", Narrow(I18N::Game::OxQuizTrue));
    SyncField(binder, &OxQuizPanelRmlModel::falseText, "false_text", Narrow(I18N::Game::OxQuizFalse));
    SyncField(binder, &OxQuizPanelRmlModel::side, "side", Rml::String(FieldName(side)));
    SyncField(binder, &OxQuizPanelRmlModel::answer, "answer", Rml::String(FieldName(answer)));
    SyncField(binder, &OxQuizPanelRmlModel::outcome, "outcome", Rml::String(OutcomeName(state, failed)));
    SyncField(binder, &OxQuizPanelRmlModel::seconds, "seconds", seconds);
    SyncField(binder, &OxQuizPanelRmlModel::imminent, "imminent",
              state.phase == Phase::Question && seconds <= kImminentSeconds);
    SyncField(binder, &OxQuizPanelRmlModel::touch, "touch", !mu::ui::ShowsPlayHudFor(mu::ui::UiExtensions()));
    UI::RmlBridge::SyncDocumentVisibilityBehind(m_view.Document(), true);
}

void OxQuizPanel::Hide()
{
    UI::RmlBridge::SyncDocumentVisibility(m_view.Document(), false);
}

void OxQuizPanel::Release()
{
    m_view.Release();
}
} // namespace UI::Events
