#include "stdafx.h"
#include "GameLogic/Automation/Talk.h"

#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"

#include <cmath>

// Target globals are defined in ZzzInterface.cpp.
extern int TargetX;
extern int TargetY;
extern int TargetType;
extern float TargetAngle;

namespace GameLogic::Automation
{
namespace
{
// Kanturu's gatekeeper stands where no path ends beside it, so the talk starts from this far (MoveHero's own rule).
constexpr float KanturuGatekeeperTalkTiles = 5.5f;

bool TalksFromHere(const OBJECT& npc)
{
    if (npc.Type != MODEL_KANTURU2ND_ENTER_NPC)
        return false;
    const float dx = npc.Position[0] - Hero->Object.Position[0];
    const float dy = npc.Position[1] - Hero->Object.Position[1];
    return std::hypot(dx, dy) <= KanturuGatekeeperTalkTiles * TERRAIN_SCALE;
}
} // namespace

void TalkToNpc(int characterIndex)
{
    if (characterIndex < 0 || characterIndex >= MAX_CHARACTERS_CLIENT)
        return;

    const OBJECT& npc = CharactersClient[characterIndex].Object;
    if (npc.Kind != KIND_NPC || !npc.Live || g_isCharacterBuff((&npc), eBuff_CrywolfNPCHide))
        return;

    Hero->MovementType = MOVEMENT_TALK;
    ActionTarget = characterIndex;
    TargetNpc = characterIndex;
    TargetX = static_cast<int>(npc.Position[0] / TERRAIN_SCALE);
    TargetY = static_cast<int>(npc.Position[1] / TERRAIN_SCALE);
    TargetType = npc.Type;
    TargetAngle = npc.Angle[2];

    if (!TalksFromHere(npc) && PathFinding2(Hero->PositionX, Hero->PositionY, TargetX, TargetY, &Hero->Path))
        SendMove(Hero, &Hero->Object);
    else
        Action(Hero, &Hero->Object, true);
}
} // namespace GameLogic::Automation
