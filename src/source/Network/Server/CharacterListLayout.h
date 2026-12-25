#pragma once

#include "Core/Platform/WinCompat.h"

namespace Network::Server
{
// Where the entries of a character list packet (0xF3 0x00) lie. The packet's size is one byte in a C1 packet,
// which is room for five characters, and two bytes in a C2 packet, which shifts everything after it by one.
struct CharacterListLayout
{
    // How far a C2 packet's fields lie behind the same fields of a C1 packet.
    int headerShift;
    int firstEntry;
    int entrySize;
    int entryCount;
};

// The entries sent by the original server, without the extended appearance.
constexpr int kOriginalCharacterEntrySize = 34;

// `headerSize` is the size of a C1 packet up to its first entry, with the entry count at `countOffset`.
constexpr CharacterListLayout ReadCharacterListLayout(const BYTE* packet, int headerSize, int countOffset)
{
    constexpr BYTE kTwoByteSizeType = 0xC2;
    const bool hasTwoByteSize = packet[0] == kTwoByteSizeType;
    const int shift = hasTwoByteSize ? 1 : 0;
    const int totalSize = hasTwoByteSize ? (packet[1] << 8) | packet[2] : packet[1];
    const int firstEntry = headerSize + shift;
    const int entryCount = packet[countOffset + shift];
    const int entrySize = entryCount > 0 ? (totalSize - firstEntry) / entryCount : kOriginalCharacterEntrySize;
    return {shift, firstEntry, entrySize, entryCount};
}
} // namespace Network::Server
