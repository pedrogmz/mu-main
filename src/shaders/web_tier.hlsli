// The browser tier: what the WGSL (WebGPU, core and compatibility mode) and GLSL ES 3.00 (WebGL2) blobs are
// compiled from, with MU_WEB_GPU_TIER defined. Those targets have no vertex-stage storage buffers (WebGL2 none at
// all, compatibility mode often zero) and no clip distances, so in this tier:
// - The bone rows and the terrain words are uint textures read with Load (textureLoad / texelFetch), bound as vertex
//   samplers in the slots the storage buffers have elsewhere.
// - There is no clipDist output. Native pipelines clamp depth (SDL's enable_depth_clip is off) and clip at w = 1
//   instead; WebGPU and WebGL clip depth, which already removes what lies before the near plane.
#ifndef MU_WEB_TIER_HLSLI
#define MU_WEB_TIER_HLSLI

#ifdef MU_WEB_GPU_TIER
// Render::kBoneTexelsWidth: one bone row (float4) per RGBA32_UINT texel, rows filled left to right, top to bottom.
static const uint BoneTexelsWidth = 1024;
// Render::kTerrainTexelsWidth: one 32-bit word of Render::TerrainHeightGrid per R32_UINT texel, in the same order.
static const uint TerrainTexelsWidth = 256;

int3 WebTierTexel(uint index, uint width)
{
    return int3(int(index % width), int(index / width), 0);
}

#endif

// No clipDist in the browser tier, nor in the *_noclip variants (MU_NO_CLIP_DISTANCE) for GPUs without Vulkan's
// shaderClipDistance, whose pipelines clip depth in hardware instead.
#if defined(MU_WEB_GPU_TIER) || defined(MU_NO_CLIP_DISTANCE)
#define MU_CLIP_DISTANCE_OUTPUT
#define MU_SET_CLIP_DISTANCE(output)
#else
#define MU_CLIP_DISTANCE_OUTPUT float clipDist : SV_ClipDistance0;
// Near-plane user clip: fragments with clipDist < 0 are discarded by the GPU. Clip-space w is the eye depth.
#define MU_SET_CLIP_DISTANCE(output) (output).clipDist = (output).pos.w - 1.0
#endif

#endif
