#pragma once

struct CHARACTER;
struct OBJECT;

namespace Engine::Characters
{
/// Converts WASD or stick input (forward/strafe in -1..1; only the direction counts) and camera yaw (degrees)
/// into an 8-way integer tile step (outStepX, outStepY in {-1, 0, 1}).
void ComputeWasdTileStep(float forward, float strafe, float cameraYawDeg, int& outStepX, int& outStepY);

/// The stick of a touch pad, each axis -1..1; it adds to the walking keys until it is set back to 0, 0.
void SetPadWalk(float forward, float strafe);

/// Processes one frame of keyboard walking for the local Hero: the walking actions of the key bindings
/// (Core::Input::KeyAction::WalkForward and the others), which have no key until the player gives them one.
/// Returns true if WASD is actively steering the hero this frame.
bool UpdateWasdWalk(CHARACTER* c, OBJECT* o);

/// Resets internal WASD walk state (e.g. when leaving the world).
void ResetWasdWalk();
} // namespace Engine::Characters
