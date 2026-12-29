#include "stdafx.h"

#include "UI/Events/DevilSquareTime.h"

#include "I18N/All.h"
#include "UI/Events/EventPreview.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "World/MapInfra/MapManager.h"

#include <RmlUi/Core/ElementDocument.h>

using namespace mu::ui::window;

namespace
{
constexpr int kSecondsPerMinute = 60;
constexpr int kImminentSeconds = 60; // the last minute is marked
constexpr std::size_t kTextLength = 128;

template <typename... Args>
std::wstring Format(const wchar_t* format, Args... args)
{
    wchar_t text[kTextLength] = {};
    mu_swprintf(text, format, args...);
    return text;
}

std::wstring FormatTime(int seconds)
{
    return Format(L"%02d:%02d", seconds / kSecondsPerMinute, seconds % kSecondsPerMinute);
}
} // namespace

CDevilSquareTime::~CDevilSquareTime()
{
    Release();
}

bool CDevilSquareTime::Create(CManager* manager)
{
    if (manager == nullptr)
        return false;

    m_manager = manager;
    m_manager->AddUIObj(INTERFACE_DEVILSQUARE_TIME, this);
    m_view.Build();
    Show(false);
    return true;
}

void CDevilSquareTime::Release()
{
    m_view.Release();
    if (m_manager != nullptr)
    {
        m_manager->RemoveUIObj(this);
        m_manager = nullptr;
    }
}

bool CDevilSquareTime::UpdateMouseEvent()
{
    // Like the other timers: it takes no pointer events, but its box still holds the pointer.
    Rml::ElementDocument* document = m_view.Document();
    return !UI::RmlBridge::IsPointerWithin(document != nullptr ? document->GetElementById("panel") : nullptr);
}

bool CDevilSquareTime::Update()
{
    if (IsVisible() && !gMapManager.InDevilSquare() && !IsPreviewed())
    {
        Show(false);
    }

    SyncView();
    return true;
}

bool CDevilSquareTime::IsPreviewed() const
{
    using UI::EventPreview::Event;
    return UI::EventPreview::IsShowing(Event::DevilSquare) || UI::EventPreview::IsShowing(Event::DevilSquareBosses);
}

float CDevilSquareTime::GetLayerDepth()
{
    return 1.3f;
}

void CDevilSquareTime::SyncView()
{
    if (!IsVisible())
    {
        m_view.Sync(false, {}, {}, {});
        return;
    }

    // What ends the wave: killing its bosses, or the start of the next one.
    std::wstring goal;
    if (m_state.maximumBosses > 0)
        goal = Format(I18N::Game::DevilSquareBossesLeft, m_state.remainingBosses, m_state.maximumBosses);
    else if (m_state.secondsUntilNextWave)
        goal = Format(I18N::Game::DevilSquareNextWave, FormatTime(*m_state.secondsUntilNextWave).c_str());

    std::wstring wave;
    if (m_state.waveNumber > 0)
        wave = Format(I18N::Game::DevilSquareWave, m_state.waveNumber, m_state.waveCount);

    m_view.Sync(true, {goal, "normal"}, {I18N::Game::TimeLeft, "normal"},
                {FormatTime(m_state.remainingSeconds),
                 m_state.remainingSeconds <= kImminentSeconds ? "imminent" : "normal"},
                {{wave, "plain"}, {Format(I18N::Game::DevilSquareScore, m_state.score), "plain"}});
}
