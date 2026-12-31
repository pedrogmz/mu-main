#pragma once

#include "GameLogic/Events/OxQuizState.h"
#include "UI/Core/WindowManager.h"
#include "UI/Core/WindowObject.h"
#include "UI/Events/EventEntryView.h"

#include <cstdint>

namespace mu::ui::window
{
// The registration for the OX event at the Arena Guard: the rules, what to expect and one button to participate.
// ox_quiz_enter.rml draws it (EventEntryView).
class CEnterOxQuiz : public CObject
{
public:
    ~CEnterOxQuiz() override;

    bool Create(CManager* manager);
    void Release();

    Rml::ElementDocument* GetFillDocument() const override { return m_view.Document(); }
    Rml::ElementDocument* GetPlacedDocument() const override { return m_view.Document(); }
    bool UpdateMouseEvent() override;
    bool UpdateKeyEvent() override;
    bool Update() override;
    bool Render() override { return true; } // RmlUi draws it
    float GetLayerDepth() override;

    void SetRegistration(const GameLogic::OxQuiz::Registration& registration);
    void OpeningProcess();
    void ClosingProcess();

private:
    int SecondsLeft() const;
    void SyncContent();

    CManager* m_manager = nullptr;
    GameLogic::OxQuiz::Registration m_registration;
    std::uint64_t m_receivedAtMs = 0;
    int m_shownSeconds = -1;
    EventEntryView m_view{"ox_quiz_enter", "Data/Interface/RmlUi/ox_quiz_enter.rml"};
};
} // namespace mu::ui::window
