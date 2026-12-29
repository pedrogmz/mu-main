#pragma once

#include "GameLogic/Events/DevilSquareState.h"
#include "UI/Core/WindowManager.h"
#include "UI/Core/WindowObject.h"
#include "UI/Events/EventTimerView.h"

namespace mu::ui::window
{
// The Devil Square HUD: the wave, the time until the next one or the bosses left, the score and the
// remaining time. devil_square_time.rml draws it (EventTimerView); C++ keeps the state of the server and
// when it is shown.
class CDevilSquareTime : public CObject
{
public:
    ~CDevilSquareTime() override;

    bool Create(CManager* manager);
    void Release();

    bool UpdateMouseEvent() override;
    Rml::ElementDocument* GetPlacedDocument() const override { return m_view.Document(); }
    bool UpdateKeyEvent() override { return true; }
    bool Update() override;
    bool Render() override { return true; } // RmlUi draws it (SyncView())
    float GetLayerDepth() override;

    // True while $preview shows it with sample values, off the event's map.
    bool IsPreviewed() const;

    void SetState(const GameLogic::DevilSquare::State& state) { m_state = state; }

private:
    void SyncView();

    CManager* m_manager = nullptr;
    GameLogic::DevilSquare::State m_state;
    EventTimerView m_view{"devil_square_time", "Data/Interface/RmlUi/devil_square_time.rml"};
};
} // namespace mu::ui::window
