#include "stdafx.h"

#include "UI/Events/EnterOxQuiz.h"

#include "Audio/DSPlaySound.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "I18N/All.h"
#include "UI/Core/WindowGeometry.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Events/OxQuizUpdates.h"

#include <string>
#include <vector>

using namespace mu::ui::window;

namespace
{
constexpr int kSecondsPerMinute = 60;
constexpr std::size_t kTextLength = 128;

template <typename... Args>
std::wstring Format(const wchar_t* format, Args... args)
{
    wchar_t text[kTextLength] = {};
    mu_swprintf(text, format, args...);
    return text;
}

// A row which only informs, in one text for the themes which list buttons.
EventEntryView::Button InfoRow(const wchar_t* name, const std::wstring& value)
{
    EventEntryView::Button row;
    row.room = name;
    row.levels = row.levelsNamed = value;
    row.label = row.room + L": " + value;
    return row;
}
} // namespace

void UI::OxQuiz::OpenRegistration(const GameLogic::OxQuiz::Registration& registration)
{
    g_pEnterOxQuiz->SetRegistration(registration);
    g_pNewUISystem->Show(INTERFACE_OX_QUIZ);
}

CEnterOxQuiz::~CEnterOxQuiz()
{
    Release();
}

bool CEnterOxQuiz::Create(CManager* manager)
{
    if (manager == nullptr)
        return false;

    m_manager = manager;
    m_manager->AddUIObj(INTERFACE_OX_QUIZ, this);
    m_view.Build();
    Show(false);
    return true;
}

void CEnterOxQuiz::Release()
{
    m_view.Release();
    if (m_manager != nullptr)
    {
        m_manager->RemoveUIObj(this);
        m_manager = nullptr;
    }
}

bool CEnterOxQuiz::UpdateMouseEvent()
{
    return !m_view.IsPointerOver();
}

bool CEnterOxQuiz::UpdateKeyEvent()
{
    if (IsVisible() && IsPress(VK_ESCAPE))
    {
        g_pNewUISystem->Hide(INTERFACE_OX_QUIZ);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    return true;
}

bool CEnterOxQuiz::Update()
{
    m_view.Sync(IsVisible());

    const bool exitPressed = m_view.TakeExitPressed();
    const bool participatePressed = m_view.TakePressedButton() >= 0; // only that button is enabled
    if (!IsVisible())
        return true;

    if (participatePressed)
    {
        // Before the window closes, which also ends the talk with the guard: the server only accepts the request of
        // someone who talks to him. He tells why, if he refuses it.
        SocketClient->ToGameServer()->SendOxQuizEnterRequest();
    }
    if (exitPressed || participatePressed || SecondsLeft() == 0)
    {
        g_pNewUISystem->Hide(INTERFACE_OX_QUIZ);
        return true;
    }

    SyncContent();
    return true;
}

float CEnterOxQuiz::GetLayerDepth()
{
    return 4.0f;
}

void CEnterOxQuiz::SetRegistration(const GameLogic::OxQuiz::Registration& registration)
{
    m_registration = registration;
    m_receivedAtMs = GetTickCount64();
    m_shownSeconds = -1;
}

void CEnterOxQuiz::OpeningProcess()
{
    // The talk with the guard stays open, see Update().
    SyncContent();
}

void CEnterOxQuiz::ClosingProcess()
{
    SocketClient->ToGameServer()->SendCloseNpcRequest();
}

int CEnterOxQuiz::SecondsLeft() const
{
    return GameLogic::OxQuiz::RemainingSeconds(m_registration.remainingSeconds, m_receivedAtMs, GetTickCount64());
}

void CEnterOxQuiz::SyncContent()
{
    const int seconds = SecondsLeft();
    if (seconds == m_shownSeconds)
        return;
    m_shownSeconds = seconds;

    std::vector<EventEntryView::Button> rows = {
        InfoRow(I18N::Game::OxQuizClosesIn,
                Format(L"%d:%02d", seconds / kSecondsPerMinute, seconds % kSecondsPerMinute)),
        InfoRow(I18N::Game::OxQuizPlayers,
                Format(I18N::Game::OxQuizPlayersMinimum, m_registration.playerCount, m_registration.minimumPlayerCount)),
        InfoRow(I18N::Game::OxQuizQuestions, std::to_wstring(m_registration.questionCount)),
        InfoRow(I18N::Game::OxQuizAnswerTime, Format(I18N::Game::OxQuizSeconds, m_registration.answerSeconds)),
    };

    EventEntryView::Button participate;
    participate.label = I18N::Game::OxQuizParticipate;
    participate.room = I18N::Game::OxQuizTitle;
    participate.levels = participate.levelsNamed = Format(I18N::Game::OxQuizMinimumLevel, m_registration.minimumLevel);
    participate.enabled = CharacterAttribute->Level >= m_registration.minimumLevel;
    rows.push_back(participate);

    m_view.SetEnterText(I18N::Game::OxQuizParticipate);
    m_view.SetContent(I18N::Game::OxQuizTitle, getMonsterName(MONSTER_ARENA_GUARD),
                      {I18N::Game::OxQuizRuleAnswer, I18N::Game::OxQuizRuleWinner, I18N::Game::OxQuizRuleLeave}, rows);
}
