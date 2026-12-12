# ADR 0005: WebGL2 Is an SDL_GPU Driver, Not a Second Renderer

**Status:** Accepted

**Date:** 2026-12-12

**Supersedes:** [ADR 0004](0004-webgpu-compatibility-is-not-a-webgl-fallback.md),
in its rule that this client gets no WebGL renderer and that WebGL users go to a
separate client. Its findings on WebGPU compatibility mode still hold.

**Follow-up:** [#2](https://github.com/pedrogmz/mu-main/issues/2) tracked the work
(pull requests #44 to #47 here, and #10 in `open-mu-browser-proxy`).

## Context

ADR 0004 left browsers without a WebGPU adapter to a separate WebGL client, and
ruled out a WebGL renderer in this client because it would mean a second
renderer, a second shader language, a second RmlUi backend and permanent dual
maintenance.

Those costs belong to a renderer written against WebGL. This client does not
draw against a graphics API: the game and RmlUi both draw through SDL_GPU, and in
the browser `XDL_wgpu` implements SDL_GPU on WebGPU. A WebGL2 implementation of
the same SDL_GPU driver table sits below the renderer, where none of those costs
apply:

- The game's renderer and `RmlUi_Renderer_SDL_GPU` are unchanged. They ask the
  device what it supports and turn effects on from the answers.
- The shaders stay one source. The HLSL already compiles to SPIR-V, and GLSL ES
  3.00 is one more SPIR-V output, next to the WGSL the browser already uses.
- No WebGL backend for SDL_GPU existed, in SDL or elsewhere, so there was
  nothing to reuse, but the driver table is bounded: about 80 functions.

The features WebGL2 lacks were few. Vertex storage buffers (bones, terrain
heights) and clip distances had to leave the browser shaders for WebGPU
compatibility mode anyway, so the browser tier now reads them from data textures
and drops the clip distance. FSR's EASU pass needs texture gathers, which GLSL ES
3.00 lacks, and is optional.

## Decision

1. **WebGL2 is an SDL_GPU driver.** `src/dependencies/XDL_webgl`
   (`SDL_gpu_webgl2.c`) implements the driver on WebGL2 and takes the
   `SDL_GPU_SHADERFORMAT_GLSL_ES` shader format. It is linked into the same
   client as `XDL_wgpu`, after WebGPU in SDL's backend table.
2. **One client for every browser.** The client tries WebGPU and falls back to
   WebGL2 when WebGPU is missing or gives no device. `SDL_GPU_DRIVER=webgl` or
   `webgpu` forces one.
3. **The page's capability ladder picks the driver, it does not redirect.**
   Before the download it tries a WebGPU core adapter, then a compatibility one,
   then WebGL2, and starts the same client; only a browser with none of them gets
   the unsupported message. `?compat=1` and `?webgl=1` force the lower rungs. The
   separate WebGL client and `mu-webgl-client-url` are gone.
4. **Effects follow the device, not the driver name.** A driver answers SDL_GPU's
   capability queries truthfully (sample counts per format, supported formats),
   and the renderer turns effects on from them. A format that ships fewer shaders
   lists them (`ShaderFormat::missingShaders`; GLSL ES lacks
   `post_fsr_easu.frag`), and the renderer skips them without an error.
5. **Browser shaders are generated.** The `WebShaders` CMake target builds WGSL
   and GLSL ES from the browser tier (`MU_WEB_GPU_TIER`); the checked-in blobs are
   its output.

Do not add a second renderer or a second RmlUi backend for a browser API. A new
graphics API in the browser is a new SDL_GPU driver.

## Consequences

- One build, one deployment and one QA path for the browser. Both drivers run
  the same game code and shaders; only the effects a device cannot run differ.
- `XDL_webgl` is our code to maintain, about 2,200 lines of C. It runs commands
  as they are recorded, emulates transfer buffers in memory, flips Y in the
  shaders and swaps the winding, and draws the swapchain offscreen before
  copying it into the canvas.
- A shader change must compile to GLSL ES 3.00 as well. `WebShaders` fails on
  one that cannot, such as a texture gather.
- WebGL2 has no FSR upscaling, no compute, no indirect draws and no storage
  resources. The game uses none of the last three in the browser.
- WebGL2 costs more CPU per draw call than WebGPU. Performance on real low-end
  hardware is not measured yet.
- Fixing the drivers' gaps is ongoing work: bugs in `XDL_wgpu` that WebGL2 did
  not share (#47) show that each driver needs its own tests in the browser, for
  example a login with the Enhanced look on each.
- ADR 0004's telemetry (how many players have no WebGPU adapter) was not
  collected first. With one client the question no longer decides whether to
  support those players, only how much to invest in WebGL2 performance.

## Considered options

- **Separate WebGL client (ADR 0004).** Rejected: two deployments, two QA
  matrices and protocol drift, for a client nobody could rebuild.
- **WebGL renderer inside this client.** Rejected for the reasons ADR 0004 gave:
  a second renderer and RmlUi backend.
- **Wait for SDL's own WebGPU backend, or a WebGL one.** SDL now has an official
  WebGPU backend, but no WebGL one, so it would not cover browsers without
  WebGPU.
- **Accept the unsupported message.** Rejected once the driver showed it could
  reach the game with every effect except FSR.
- **SDL_GPU driver on WebGL2.** Chosen.

## References

- [WebGL2 driver](../../src/dependencies/XDL_webgl/src/SDL_gpu_webgl2.c)
- [Driver table and fallback](../../src/dependencies/XDL_wgpu/src/SDL_gpu.c)
- [Shader formats per device](../../src/source/Render/Renderer/GpuShaderFormats.h)
- [Browser shader build](../build/README.md)
- [Web preflight](../../../open-mu-browser-proxy/public/index.html)
