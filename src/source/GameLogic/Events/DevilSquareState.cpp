#include "GameLogic/Events/DevilSquareState.h"

namespace GameLogic::DevilSquare
{
namespace
{
// Offsets of DevilSquareStateExtended, a C1 header with sub code.
constexpr int WaveNumberOffset = 4;
constexpr int WaveCountOffset = 5;
constexpr int RemainingSecondsOffset = 6;
constexpr int SecondsUntilNextWaveOffset = 8;
constexpr int ScoreOffset = 10;
constexpr int RemainingBossesOffset = 14;
constexpr int MaximumBossesOffset = 16;
constexpr int StateSize = 18;

constexpr int NoNextWave = 0xFFFF;

int ReadUInt16(const std::uint8_t* data)
{
    return data[0] | (data[1] << 8);
}

std::uint32_t ReadUInt32(const std::uint8_t* data)
{
    return static_cast<std::uint32_t>(ReadUInt16(data)) | (static_cast<std::uint32_t>(ReadUInt16(data + 2)) << 16);
}
} // namespace

std::optional<State> ReadState(const std::uint8_t* data, std::int32_t size)
{
    if (data == nullptr || size < StateSize)
    {
        return std::nullopt;
    }

    State state;
    state.waveNumber = data[WaveNumberOffset];
    state.waveCount = data[WaveCountOffset];
    state.remainingSeconds = ReadUInt16(data + RemainingSecondsOffset);
    if (const int next = ReadUInt16(data + SecondsUntilNextWaveOffset); next != NoNextWave)
    {
        state.secondsUntilNextWave = next;
    }
    state.score = ReadUInt32(data + ScoreOffset);
    state.remainingBosses = ReadUInt16(data + RemainingBossesOffset);
    state.maximumBosses = ReadUInt16(data + MaximumBossesOffset);
    return state;
}
} // namespace GameLogic::DevilSquare
