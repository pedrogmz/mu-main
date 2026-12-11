// Public additions of the WebGL2 SDL GPU driver (XDL_webgl) on top of stock SDL3's SDL_gpu.h.
#ifndef XDL_webgl_h_
#define XDL_webgl_h_

#include <SDL3/SDL_gpu.h>

// GLSL ES 3.00 shader source for the WebGL2 driver ("webgl"); pass to SDL_CreateGPUDevice() and
// SDL_GPUShaderCreateInfo.format. The driver finds each resource by a name made from its SDL slot (see
// tools/spv2gles.py): uniform buffer N is the block mu_vs_ubN / mu_fs_ubN, sampler N the uniform mu_vs_tN / mu_fs_tN,
// and the varying at location N is mu_vN in both stages. Vertex shaders write depth in GL's -w..w and flip Y.
#define SDL_GPU_SHADERFORMAT_GLSL_ES (1u << 7)

#define SDL_PROP_GPU_DEVICE_CREATE_SHADERS_GLSL_ES_BOOLEAN "SDL.gpu.device.create.shaders.glsles"

#endif // XDL_webgl_h_
