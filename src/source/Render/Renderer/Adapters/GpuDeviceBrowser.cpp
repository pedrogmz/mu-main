#include "Render/Renderer/GpuDevice.h"

namespace Render
{

// SDL picks the driver; the target adds no properties of its own.
void AddTargetGpuDeviceProperties(SDL_PropertiesID) {}

// A wait gives the page the thread, and the browser then destroys the canvas texture the frame draws into: WebGPU
// rejects the frame's whole command buffer.
bool TargetFramesMayWait()
{
    return false;
}

} // namespace Render
