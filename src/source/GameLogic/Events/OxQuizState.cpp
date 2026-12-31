#include "GameLogic/Events/OxQuizState.h"

#include <algorithm>
#include <utility>

namespace GameLogic::OxQuiz
{
namespace
{
// Offsets of OxQuizRegistrationExtended, a C1 header with sub code.
constexpr int RegistrationSecondsOffset = 4;
constexpr int PlayerCountOffset = 6;
constexpr int MinimumPlayerCountOffset = 8;
constexpr int MaximumPlayerCountOffset = 10;
constexpr int MinimumLevelOffset = 12;
constexpr int QuestionCountOffset = 14;
constexpr int AnswerSecondsOffset = 15;
constexpr int RegistrationSize = 16;

// Offsets of OxQuizStateExtended, a C2 header with sub code.
constexpr int PhaseOffset = 5;
constexpr int RoundOffset = 6;
constexpr int RoundCountOffset = 7;
constexpr int IsContestantOffset = 8;
constexpr int IsAnswerTrueOffset = 9;
constexpr int RemainingPlayersOffset = 10;
constexpr int StateSecondsOffset = 12;
constexpr int QuestionOffset = 14;

constexpr int FieldBottom = 179;
constexpr int FieldTop = 200;
constexpr int TrueFieldLeft = 156;
constexpr int TrueFieldRight = 177;
constexpr int FalseFieldLeft = 182;
constexpr int FalseFieldRight = 203;

constexpr std::uint64_t MillisecondsPerSecond = 1000;

int ReadUInt16(const std::uint8_t* data)
{
    return data[0] | (data[1] << 8);
}
} // namespace

std::optional<Registration> ReadRegistration(const std::uint8_t* data, std::int32_t size)
{
    if (data == nullptr || size < RegistrationSize)
    {
        return std::nullopt;
    }

    Registration registration;
    registration.remainingSeconds = ReadUInt16(data + RegistrationSecondsOffset);
    registration.playerCount = ReadUInt16(data + PlayerCountOffset);
    registration.minimumPlayerCount = ReadUInt16(data + MinimumPlayerCountOffset);
    registration.maximumPlayerCount = ReadUInt16(data + MaximumPlayerCountOffset);
    registration.minimumLevel = ReadUInt16(data + MinimumLevelOffset);
    registration.questionCount = data[QuestionCountOffset];
    registration.answerSeconds = data[AnswerSecondsOffset];
    return registration;
}

std::optional<State> ReadState(const std::uint8_t* data, std::int32_t size)
{
    if (data == nullptr || size < QuestionOffset || data[PhaseOffset] > static_cast<std::uint8_t>(Phase::Ended))
    {
        return std::nullopt;
    }

    State state;
    state.phase = static_cast<Phase>(data[PhaseOffset]);
    state.round = data[RoundOffset];
    state.roundCount = data[RoundCountOffset];
    state.isContestant = data[IsContestantOffset] != 0;
    state.isAnswerTrue = data[IsAnswerTrueOffset] != 0;
    state.remainingPlayers = ReadUInt16(data + RemainingPlayersOffset);
    state.remainingSeconds = ReadUInt16(data + StateSecondsOffset);
    // The text ends with the message or with a zero.
    state.question.assign(data + QuestionOffset, std::find(data + QuestionOffset, data + size, std::uint8_t{0}));
    return state;
}

std::optional<bool> AnswerAt(int x, int y)
{
    if (y < FieldBottom || y > FieldTop)
    {
        return std::nullopt;
    }
    if (x >= TrueFieldLeft && x <= TrueFieldRight)
    {
        return true;
    }
    if (x >= FalseFieldLeft && x <= FalseFieldRight)
    {
        return false;
    }
    return std::nullopt;
}

int RemainingSeconds(int seconds, std::uint64_t receivedAtMs, std::uint64_t nowMs)
{
    const std::uint64_t elapsed = nowMs > receivedAtMs ? (nowMs - receivedAtMs) / MillisecondsPerSecond : 0;
    return elapsed >= static_cast<std::uint64_t>(seconds) ? 0 : seconds - static_cast<int>(elapsed);
}

void Progress::Apply(State state, std::uint64_t nowMs)
{
    if (state.phase == Phase::Ended)
    {
        Clear();
        return;
    }

    m_hasJustFailed =
        state.phase == Phase::Answer && !state.isContestant && m_state.has_value() && m_state->isContestant;
    m_state = std::move(state);
    m_receivedAtMs = nowMs;
}

void Progress::Clear()
{
    m_state.reset();
    m_hasJustFailed = false;
}

int Progress::SecondsLeft(std::uint64_t nowMs) const
{
    return m_state ? RemainingSeconds(m_state->remainingSeconds, m_receivedAtMs, nowMs) : 0;
}

Progress& Received()
{
    static Progress progress;
    return progress;
}
} // namespace GameLogic::OxQuiz
