#pragma once

#include "Core/Platform/WinCompat.h"
#include "Core/Globals/_enum.h"

#include <array>
#include <cstdint>
#include <optional>

namespace Network::Packets
{
// OpenMU's GameServer/RemoteView/MiniGames/Extensions.cs::ToIllusionTempleCharacterClass
// encodes BF04 classes as evolution:line nibbles. Plain server class numbers are not this format
// and cannot be auto-detected: their values overlap valid packed base classes.
constexpr std::optional<SERVER_CLASS_TYPE> DecodeIllusionTempleClass(std::uint8_t wireClass)
{
    struct WireClass
    {
        std::uint8_t wire;
        SERVER_CLASS_TYPE serverClass;
    };
    constexpr std::array<WireClass, 27> Classes{{
        {0x00, DarkWizard},      // line 0, step 0
        {0x20, SoulMaster},      // line 0, step 2
        {0x30, GrandMaster},     // line 0, step 3
        {0x01, DarkKnight},      // line 1, step 0
        {0x21, BladeKnight},     // line 1, step 2
        {0x31, BladeMaster},     // line 1, step 3
        {0x02, FairyElf},        // line 2, step 0
        {0x22, MuseElf},         // line 2, step 2
        {0x32, HighElf},         // line 2, step 3
        {0x03, MagicGladiator},  // line 3, step 0
        {0x33, DuelMaster},      // line 3, step 3
        {0x04, DarkLord},        // line 4, step 0
        {0x34, LordEmperor},     // line 4, step 3
        {0x05, Summoner},        // line 5, step 0
        {0x25, BloodySummoner},  // line 5, step 2
        {0x35, DimensionMaster}, // line 5, step 3
        {0x06, RageFighter},     // line 6, step 0
        {0x36, FistMaster},      // line 6, step 3
        {0x07, GrowLancer},      // line 7, step 0
        {0x27, MirageLancer},    // line 7, step 2
        {0x37, ShiningLancer},   // line 7, step 3
        {0x08, RuneWizard},      // line 8, step 0
        {0x28, RuneSpellMaster}, // line 8, step 2
        {0x38, GrandRuneMaster}, // line 8, step 3
        {0x09, IllusionKnight},  // line 9, step 0
        {0x29, MirageKnight},    // line 9, step 2
        {0x39, IllusionMaster},  // line 9, step 3
    }};
    for (const auto& entry : Classes)
    {
        if (entry.wire == wireClass)
            return entry.serverClass;
    }
    return std::nullopt;
}
} // namespace Network::Packets
