// Mouse-free talking to an NPC.
#pragma once

namespace GameLogic::Automation
{
// Walks to the NPC in that slot of CharactersClient and talks to it on arrival, as a click on it does.
void TalkToNpc(int characterIndex);
} // namespace GameLogic::Automation
