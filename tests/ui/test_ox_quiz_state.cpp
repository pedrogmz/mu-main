#include "doctest.h"

#include "GameLogic/Events/OxQuizState.h"

#include <string_view>
#include <vector>

using namespace GameLogic::OxQuiz;

namespace
{
using Packet = std::vector<std::uint8_t>;

Packet MakeState(std::uint8_t phase, bool isContestant, std::string_view question)
{
    Packet packet = {0xC2, 0, 0, 0xF5, 0x21, phase, 3, 10, isContestant, 1, 0x2C, 0x01, 30, 0};
    packet.insert(packet.end(), question.begin(), question.end());
    packet[2] = static_cast<std::uint8_t>(packet.size());
    return packet;
}

State StateOf(Phase phase, bool isContestant)
{
    State state;
    state.phase = phase;
    state.isContestant = isContestant;
    state.remainingSeconds = 30;
    return state;
}
} // namespace

TEST_CASE("the registration of the OX event is read")
{
    const Packet packet = {0xC1, 16, 0xF5, 0x1F, 0x2C, 0x01, 7, 0, 5, 0, 200, 0, 0x2C, 0x01, 10, 30};
    const auto registration = ReadRegistration(packet.data(), static_cast<std::int32_t>(packet.size()));
    REQUIRE(registration);
    CHECK(registration->remainingSeconds == 300);
    CHECK(registration->playerCount == 7);
    CHECK(registration->minimumPlayerCount == 5);
    CHECK(registration->maximumPlayerCount == 200);
    CHECK(registration->minimumLevel == 300);
    CHECK(registration->questionCount == 10);
    CHECK(registration->answerSeconds == 30);
    CHECK_FALSE(ReadRegistration(packet.data(), static_cast<std::int32_t>(packet.size()) - 1));
    CHECK_FALSE(ReadRegistration(nullptr, 16));
}

TEST_CASE("the state of the OX event is read with its question")
{
    const Packet packet = MakeState(2, true, "\xC2\xBFNoria?");
    const auto state = ReadState(packet.data(), static_cast<std::int32_t>(packet.size()));
    REQUIRE(state);
    CHECK(state->phase == Phase::Answer);
    CHECK(state->round == 3);
    CHECK(state->roundCount == 10);
    CHECK(state->isContestant);
    CHECK(state->isAnswerTrue);
    CHECK(state->remainingPlayers == 300);
    CHECK(state->remainingSeconds == 30);
    CHECK(state->question == "\xC2\xBFNoria?");
}

TEST_CASE("the question of the OX event ends at a zero and may be empty")
{
    using namespace std::string_view_literals;
    const Packet padded = MakeState(1, true, "Yes\0\0"sv);
    CHECK(ReadState(padded.data(), static_cast<std::int32_t>(padded.size()))->question == "Yes");
    const Packet empty = MakeState(0, true, "");
    CHECK(ReadState(empty.data(), static_cast<std::int32_t>(empty.size()))->question.empty());
}

TEST_CASE("a short or unknown state of the OX event is refused")
{
    const Packet packet = MakeState(1, true, "");
    CHECK_FALSE(ReadState(packet.data(), static_cast<std::int32_t>(packet.size()) - 1));
    CHECK_FALSE(ReadState(nullptr, 14));
    const Packet unknown = MakeState(4, true, "");
    CHECK_FALSE(ReadState(unknown.data(), static_cast<std::int32_t>(unknown.size())));
}

TEST_CASE("only the two fields of the board are answers")
{
    CHECK(AnswerAt(156, 179) == true);
    CHECK(AnswerAt(177, 200) == true);
    CHECK(AnswerAt(182, 179) == false);
    CHECK(AnswerAt(203, 200) == false);
    CHECK_FALSE(AnswerAt(155, 190).has_value());
    CHECK_FALSE(AnswerAt(178, 190).has_value());
    CHECK_FALSE(AnswerAt(181, 190).has_value());
    CHECK_FALSE(AnswerAt(204, 190).has_value());
    CHECK_FALSE(AnswerAt(167, 178).has_value());
    CHECK_FALSE(AnswerAt(167, 201).has_value());
}

TEST_CASE("the time of the OX event runs down on its own")
{
    CHECK(RemainingSeconds(30, 1000, 1000) == 30);
    CHECK(RemainingSeconds(30, 1000, 1999) == 30);
    CHECK(RemainingSeconds(30, 1000, 2000) == 29);
    CHECK(RemainingSeconds(30, 1000, 900) == 30);
    CHECK(RemainingSeconds(30, 1000, 99000) == 0);
}

TEST_CASE("who fails an answer is told so once")
{
    Progress progress;
    progress.Apply(StateOf(Phase::Question, true), 0);
    CHECK(progress.SecondsLeft(5000) == 25);
    CHECK_FALSE(progress.HasJustFailed());
    progress.Apply(StateOf(Phase::Answer, false), 0);
    CHECK(progress.HasJustFailed());
    progress.Apply(StateOf(Phase::Question, false), 0);
    CHECK_FALSE(progress.HasJustFailed());
    progress.Apply(StateOf(Phase::Answer, false), 0);
    CHECK_FALSE(progress.HasJustFailed());
}

TEST_CASE("the end of the OX event leaves nothing to show")
{
    Progress progress;
    progress.Apply(StateOf(Phase::Question, true), 0);
    REQUIRE(progress.Current());
    progress.Apply(StateOf(Phase::Ended, true), 0);
    CHECK_FALSE(progress.Current());
    CHECK(progress.SecondsLeft(0) == 0);
}
