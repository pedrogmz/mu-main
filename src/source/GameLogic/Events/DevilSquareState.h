#pragma once

#include <cstdint>
#include <optional>

namespace GameLogic::DevilSquare
{
// The progress of a running Devil Square, as OpenMU sends it every second.
struct State
{
    int waveNumber = 0; // the most recently started wave, from 1; 0 before the first one
    int waveCount = 0;
    int remainingSeconds = 0;                // 0: the event ended
    std::optional<int> secondsUntilNextWave; // nothing on the last wave
    std::uint32_t score = 0;
    int remainingBosses = 0;
    int maximumBosses = 0; // 0: the monsters of the wave respawn, so there is nothing to count
};

// Reads DevilSquareStateExtended (C1 F5 1D). Returns nothing when the message is too short.
std::optional<State> ReadState(const std::uint8_t* data, std::int32_t size);
} // namespace GameLogic::DevilSquare
