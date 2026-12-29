#include "doctest.h"

#include "GameLogic/Events/DevilSquareState.h"

#include <vector>

using GameLogic::DevilSquare::ReadState;

namespace
{
using Packet = std::vector<std::uint8_t>;

Packet MakePacket()
{
    return {0xC1, 18, 0xF5, 0x1D, 2, 4, 0x2C, 0x01, 83, 0, 0x70, 0x11, 0x01, 0, 3, 0, 5, 0};
}
} // namespace

TEST_CASE("the progress of a Devil Square is read")
{
    const Packet packet = MakePacket();
    const auto state = ReadState(packet.data(), static_cast<std::int32_t>(packet.size()));
    REQUIRE(state);
    CHECK(state->waveNumber == 2);
    CHECK(state->waveCount == 4);
    CHECK(state->remainingSeconds == 300);
    CHECK(state->secondsUntilNextWave == 83);
    CHECK(state->score == 70000);
    CHECK(state->remainingBosses == 3);
    CHECK(state->maximumBosses == 5);
}

TEST_CASE("the last wave of a Devil Square has no next one")
{
    Packet packet = MakePacket();
    packet[8] = 0xFF;
    packet[9] = 0xFF;
    const auto state = ReadState(packet.data(), static_cast<std::int32_t>(packet.size()));
    REQUIRE(state);
    CHECK_FALSE(state->secondsUntilNextWave);
}

TEST_CASE("a short Devil Square message is refused")
{
    const Packet packet = MakePacket();
    CHECK_FALSE(ReadState(packet.data(), static_cast<std::int32_t>(packet.size()) - 1));
    CHECK_FALSE(ReadState(nullptr, 18));
}
