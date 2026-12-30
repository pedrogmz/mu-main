#include "stdafx.h"
#include "GameLogic/Automation/Nearby.h"

#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzObject.h"

#include <cmath>

namespace GameLogic::Automation
{
namespace
{
bool IsShown(const OBJECT& object)
{
    return object.Live && object.Visible && object.Alpha > 0.f;
}
} // namespace

float DistanceInTiles(const OBJECT& object)
{
    const float dx = object.Position[0] - Hero->Object.Position[0];
    const float dy = object.Position[1] - Hero->Object.Position[1];
    return std::hypot(dx, dy) / TERRAIN_SCALE;
}

bool IsLivingMonster(const CHARACTER& character)
{
    return character.Object.Kind == KIND_MONSTER && character.Dead == 0 && IsShown(character.Object);
}

const CHARACTER* FindNearestMonster(float maximumTiles, const std::function<bool(const CHARACTER&)>& accepts)
{
    const CHARACTER* nearest = nullptr;
    float nearestTiles = maximumTiles;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
    {
        const CHARACTER& candidate = CharactersClient[i];
        if (!IsLivingMonster(candidate) || !accepts(candidate))
            continue;
        const float tiles = DistanceInTiles(candidate.Object);
        if (tiles <= nearestTiles)
        {
            nearestTiles = tiles;
            nearest = &candidate;
        }
    }
    return nearest;
}

int FindNearestNpc(float maximumTiles)
{
    int nearest = NothingNearby;
    float nearestTiles = maximumTiles;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
    {
        const OBJECT& object = CharactersClient[i].Object;
        if (object.Kind != KIND_NPC || !IsShown(object))
            continue;
        const float tiles = DistanceInTiles(object);
        if (tiles <= nearestTiles)
        {
            nearestTiles = tiles;
            nearest = i;
        }
    }
    return nearest;
}

int FindNearestDrop(float maximumTiles)
{
    int nearest = NothingNearby;
    float nearestTiles = maximumTiles;
    for (int i = 0; i < MAX_ITEMS; ++i)
    {
        const OBJECT& object = Items[i].Object;
        if (!object.Live || !object.Visible)
            continue;
        const float tiles = DistanceInTiles(object);
        if (tiles <= nearestTiles)
        {
            nearestTiles = tiles;
            nearest = i;
        }
    }
    return nearest;
}
} // namespace GameLogic::Automation
