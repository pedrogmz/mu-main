#pragma once

#include <cstdint>
#include <optional>
#include <string>

// The OX event of OpenMU: a statement is shown, and the players answer by standing on the O (true) or on the X (false).
namespace GameLogic::OxQuiz
{
// What the Arena Guard tells while the players can register.
struct Registration
{
    int remainingSeconds = 0;
    int playerCount = 0;
    int minimumPlayerCount = 0;
    int maximumPlayerCount = 0;
    int minimumLevel = 0;
    int questionCount = 0;
    int answerSeconds = 0;
};

enum class Phase
{
    Starting,
    Question,
    Answer,
    Ended,
};

// The state of the running event, sent once per phase.
struct State
{
    Phase phase = Phase::Starting;
    int round = 0;
    int roundCount = 0;
    bool isContestant = false; // false: out, or only watching
    bool isAnswerTrue = false; // only in the answer phase
    int remainingPlayers = 0;
    int remainingSeconds = 0; // of this phase
    std::string question;     // UTF-8
};

// Read OxQuizRegistrationExtended (C1 F5 1F) and OxQuizStateExtended (C2 F5 21). They return nothing for a message which
// is too short or has an unknown phase.
std::optional<Registration> ReadRegistration(const std::uint8_t* data, std::int32_t size);
std::optional<State> ReadState(const std::uint8_t* data, std::int32_t size);

// The answer which a player gives by standing on the tile: true on the O, false on the X, nothing elsewhere. The server
// decides with the same tiles.
std::optional<bool> AnswerAt(int x, int y);

// The tiles of the board's gate; the server blocks them while the quiz runs.
constexpr int GateX = 179;
constexpr int GateY = 176;

// The seconds left of a time which the server sent only once.
int RemainingSeconds(int seconds, std::uint64_t receivedAtMs, std::uint64_t nowMs);

// The running event as this client knows it.
class Progress
{
public:
    void Apply(State state, std::uint64_t nowMs);
    void Clear();

    // Nothing while no event runs.
    const std::optional<State>& Current() const { return m_state; }
    int SecondsLeft(std::uint64_t nowMs) const;
    // This answer put the hero out.
    bool HasJustFailed() const { return m_hasJustFailed; }

private:
    std::optional<State> m_state;
    std::uint64_t m_receivedAtMs = 0;
    bool m_hasJustFailed = false;
};

// What the server sent.
Progress& Received();
} // namespace GameLogic::OxQuiz
