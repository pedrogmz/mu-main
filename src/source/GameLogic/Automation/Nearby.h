// What stands or lies close to the controlled character, for controls that have no cursor to point with.
#pragma once

#include "Core/Globals/_struct.h"

#include <functional>

namespace GameLogic::Automation
{
inline constexpr int NothingNearby = -1;

// Tiles between the hero and `object`, as the crow flies.
[[nodiscard]] float DistanceInTiles(const OBJECT& object);

// Whether a living monster the hero can see and strike.
[[nodiscard]] bool IsLivingMonster(const CHARACTER& character);

// The nearest living monster within `maximumTiles` that `accepts` takes, or null.
[[nodiscard]] const CHARACTER* FindNearestMonster(float maximumTiles,
                                                  const std::function<bool(const CHARACTER&)>& accepts);

// The slot in CharactersClient of the nearest NPC within `maximumTiles`, or NothingNearby.
[[nodiscard]] int FindNearestNpc(float maximumTiles);

// The slot in Items of the nearest drop within `maximumTiles`, or NothingNearby.
[[nodiscard]] int FindNearestDrop(float maximumTiles);
} // namespace GameLogic::Automation
