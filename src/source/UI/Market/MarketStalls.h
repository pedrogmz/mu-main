#pragma once

#include "GameLogic/Market/Market.h"

#include <vector>

class CHARACTER;

// The stalls of the sellers in Loren Market: characters of the map with a shop title.
namespace UI::Market
{
// Marks the characters which are stalls, with their number of items as the title.
void ShowStalls(const std::vector<GameLogic::Market::Stall>& stalls);
// Opens the items of a stall. Returns false when the character is none.
bool OpenStall(CHARACTER* character);
// Whether a click on the character with this index opens a stall: not beside a trade or an NPC's window.
bool IsClickableStall(int characterIndex);
} // namespace UI::Market
