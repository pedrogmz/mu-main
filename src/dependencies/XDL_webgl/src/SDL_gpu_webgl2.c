// SDL GPU driver on WebGL2 ("webgl"), for browsers without WebGPU. Built into XDL_wgpu's SDL_gpu.c backend table
// after WebGPU, so the same build tries WebGPU first and falls back to this one.
//
// How it maps SDL GPU onto WebGL2:
// - WebGL has one context and no command queue, so every command runs when it is recorded. A command buffer only
//   remembers what SDL's validation needs, a fence is signaled when submitted, and a transfer buffer is plain memory.
// - Shaders are GLSL ES 3.00 from tools/spv2gles.py, which names every resource after its SDL slot. A program is
//   linked once per vertex and fragment shader pair and shared by the pipelines that use the pair.
// - Uniform data goes into one ring buffer, bound with glBindBufferRange per draw: vertex slot N at binding point N,
//   fragment slot N at kFragmentUniformBase + N. Sampler slot N is texture unit N (fragment) or kVertexUnitBase + N.
// - SDL's render targets hold their first row at the top. The shaders flip Y, so GL writes rows in that order too and
//   viewports and scissors carry over unchanged; the swapchain is an offscreen texture flipped into the canvas when
//   the command buffer that acquired it is submitted. The flip mirrors the winding, so the front face is swapped.
// - WebGL2 has no base vertex or base instance: draws move the attribute pointers instead.
// - Multisampled textures are renderbuffers: SDL only renders into them and resolves them.

#include "SDL_internal.h"

#include "SDL_sysgpu.h"
#include <XDL_webgl.h>

#include <GLES3/gl3.h>
#include <webgl/webgl2.h> // getBufferSubData, which GLES 3.0 lacks
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

#define WEBGL_MAX_UNIFORM_SLOTS 4
#define WEBGL_FRAGMENT_UNIFORM_BASE WEBGL_MAX_UNIFORM_SLOTS
#define WEBGL_VERTEX_UNIT_BASE 16
#define WEBGL_MAX_FRAMEBUFFERS 64
#define WEBGL_MAX_VERTEX_ATTRIBUTES 16
#define WEBGL_MAX_TEXTURE_UNITS (WEBGL_VERTEX_UNIT_BASE + MAX_TEXTURE_SAMPLERS_PER_STAGE)
#define WEBGL_UNIFORM_BINDING_POINTS (2 * WEBGL_MAX_UNIFORM_SLOTS)

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

// ---------------------------------------------------------------------------------------------------------------------
// Types

typedef struct WebGLRenderer WebGLRenderer;

typedef struct WebGLFormat
{
    GLenum internalFormat;
    GLenum format;
    GLenum type;
    Uint32 bytesPerPixel;
    bool renderable;      // without extensions
    bool floatRenderable; // with EXT_color_buffer_float
    bool filterable;
    bool swapRedBlue;     // BGRA: stored as RGBA, converted on upload and download
    bool depth;
    bool stencil;
} WebGLFormat;

typedef struct WebGLTexture
{
    TextureCommonHeader header;
    GLuint texture;      // 0 for a multisampled texture
    GLuint renderbuffer; // multisampled textures only
    GLenum target;
    WebGLFormat format;
} WebGLTexture;

typedef struct WebGLBuffer
{
    GLuint buffer;
    GLenum target; // GL_ELEMENT_ARRAY_BUFFER for index buffers: WebGL forbids them on any other target
    Uint32 size;
} WebGLBuffer;

typedef struct WebGLTransferBuffer
{
    Uint8 *data;
    Uint32 size;
} WebGLTransferBuffer;

typedef struct WebGLSampler
{
    GLuint sampler;
} WebGLSampler;

typedef struct WebGLShader
{
    GLuint shader;
    // Unique for the device's lifetime; GL reuses the names of deleted shaders, so programs are cached by this.
    Uint32 serial;
    SDL_GPUShaderStage stage;
    Uint32 numSamplers;
    Uint32 numUniformBuffers;
} WebGLShader;

// One linked program per vertex and fragment shader pair.
typedef struct WebGLProgram
{
    Uint32 vertexSerial;
    Uint32 fragmentSerial;
    GLuint program;
    // The block size each uniform slot binds, 0 for a slot the program does not use.
    GLint vertexUniformSize[WEBGL_MAX_UNIFORM_SLOTS];
    GLint fragmentUniformSize[WEBGL_MAX_UNIFORM_SLOTS];
} WebGLProgram;

typedef struct WebGLVertexAttribute
{
    GLuint location;
    Uint32 bufferSlot;
    Uint32 offset;
    GLint size;
    GLenum type;
    bool normalized;
    bool integer;
} WebGLVertexAttribute;

typedef struct WebGLGraphicsPipeline
{
    GraphicsPipelineCommonHeader header;
    WebGLProgram *program;
    GLenum primitive;

    SDL_GPUVertexBufferDescription vertexBuffers[MAX_VERTEX_BUFFERS];
    Uint32 numVertexBuffers;
    WebGLVertexAttribute attributes[WEBGL_MAX_VERTEX_ATTRIBUTES];
    Uint32 numAttributes;

    SDL_GPURasterizerState rasterizer;
    SDL_GPUDepthStencilState depthStencil;
    SDL_GPUColorTargetBlendState blend;
    bool hasColorTarget;
    bool alphaToCoverage;
} WebGLGraphicsPipeline;

typedef struct WebGLFence
{
    bool signaled;
} WebGLFence;

typedef struct WebGLUniformSlot
{
    Uint8 *data;
    Uint32 capacity;
    Uint32 length;
    bool dirty; // Pushed since its binding point's buffer last got it.
} WebGLUniformSlot;

// What GL last got for a vertex attribute location, so a draw only calls GL for what changed. Zeroed: unknown.
typedef struct WebGLAttributeState
{
    bool known;
    bool integer;
    bool normalized;
    GLint size;
    GLenum type;
    GLsizei stride;
    GLuint buffer;
    GLuint divisor;
    intptr_t offset;
} WebGLAttributeState;

// What a texture unit holds; texture 0 or sampler 0 is unknown (or nothing), so the next bind always reaches GL.
typedef struct WebGLTextureUnit
{
    GLenum target;
    GLuint texture;
    GLuint sampler;
} WebGLTextureUnit;

typedef struct WebGLCommandBuffer
{
    CommandBufferCommonHeader common;
    WebGLRenderer *renderer;
    bool presentPending;
} WebGLCommandBuffer;

typedef struct WebGLFramebufferKey
{
    GLuint colors[MAX_COLOR_TARGET_BINDINGS];
    GLuint colorRenderbuffers[MAX_COLOR_TARGET_BINDINGS];
    Uint32 colorLevels[MAX_COLOR_TARGET_BINDINGS];
    Uint32 colorLayers[MAX_COLOR_TARGET_BINDINGS];
    Uint32 numColors;
    GLuint depth;
    GLuint depthRenderbuffer;
    Uint32 depthLevel;
    Uint32 depthLayer;
} WebGLFramebufferKey;

typedef struct WebGLFramebuffer
{
    WebGLFramebufferKey key;
    GLuint framebuffer;
    Uint64 lastUse;
} WebGLFramebuffer;

typedef struct WebGLPendingResolve
{
    WebGLTexture *source;
    SDL_GPUTexture *destination;
    Uint32 level;
    Uint32 layer;
} WebGLPendingResolve;

struct WebGLRenderer
{
    SDL_GPUDevice *sdlDevice;
    EMSCRIPTEN_WEBGL_CONTEXT_HANDLE context;
    char canvasSelector[128];
    SDL_Window *window;

    bool colorBufferFloat;
    bool textureFloatLinear;
    bool anisotropy;
    GLfloat maxAnisotropy;
    GLint maxSamples;

    GLuint vertexArray;
    GLuint readFramebuffer;
    GLuint drawFramebuffer;

    // A buffer per uniform binding point, replaced whole (glBufferData) when its slot changes. ANGLE turns that into
    // a D3D11 Map(WRITE_DISCARD), which never waits; small writes into one shared buffer the GPU still reads made
    // WebGL2 run at a quarter of WebGPU's frame rate on Windows (issue 49).
    GLuint uniformBuffers[WEBGL_UNIFORM_BINDING_POINTS];
    Uint32 uniformBufferSizes[WEBGL_UNIFORM_BINDING_POINTS];
    Uint8 *uniformScratch; // A slot's data padded to its block size.
    Uint32 uniformScratchSize;

    // The GL state draws set, cached: WebGL calls are costly (Firefox sends each to its GPU process), and a frame
    // draws hundreds of times with mostly the same attributes, textures and capabilities.
    GLuint arrayBuffer;
    WebGLAttributeState attributeStates[WEBGL_MAX_VERTEX_ATTRIBUTES];
    Uint32 activeUnit;
    WebGLTextureUnit textureUnits[WEBGL_MAX_TEXTURE_UNITS];
    Uint32 knownCapabilities;   // WebGLCapability bits whose state below is known
    Uint32 enabledCapabilities; // WebGLCapability bits GL has enabled

    Uint32 nextShaderSerial;
    WebGLProgram **programs;
    Uint32 numPrograms;
    Uint32 programCapacity;

    WebGLFramebuffer framebuffers[WEBGL_MAX_FRAMEBUFFERS];
    Uint32 numFramebuffers;
    Uint64 framebufferUse;

    WebGLTexture *swapchain;
    SDL_GPUSwapchainComposition composition;

    // Render pass state.
    bool inRenderPass;
    Uint32 passWidth;
    Uint32 passHeight;
    WebGLPendingResolve resolves[MAX_COLOR_TARGET_BINDINGS];
    Uint32 numResolves;
    WebGLGraphicsPipeline *pipeline;
    SDL_GPUBufferBinding vertexBindings[MAX_VERTEX_BUFFERS];
    WebGLBuffer *vertexBuffers[MAX_VERTEX_BUFFERS];
    WebGLBuffer *indexBuffer;
    Uint32 indexOffset;
    GLenum indexType;
    Uint32 indexSize;
    Uint32 enabledAttributes; // bit per location
    WebGLUniformSlot vertexUniforms[WEBGL_MAX_UNIFORM_SLOTS];
    WebGLUniformSlot fragmentUniforms[WEBGL_MAX_UNIFORM_SLOTS];
    Uint8 stencilReference;
    SDL_FColor blendConstants;

    WebGLCommandBuffer **freeCommandBuffers;
    Uint32 numFreeCommandBuffers;
    Uint32 freeCommandBufferCapacity;
};

// ---------------------------------------------------------------------------------------------------------------------
// Formats

static WebGLFormat WEBGL_INTERNAL_Format(SDL_GPUTextureFormat format)
{
    WebGLFormat f;
    SDL_zero(f);
#define COLOR(i, fm, t, bpp, rend, frend, filt) \
    f.internalFormat = i; f.format = fm; f.type = t; f.bytesPerPixel = bpp; f.renderable = rend; \
    f.floatRenderable = frend; f.filterable = filt; break;
#define DEPTH(i, fm, t, bpp, st) \
    f.internalFormat = i; f.format = fm; f.type = t; f.bytesPerPixel = bpp; f.renderable = true; \
    f.depth = true; f.stencil = st; break;
    switch (format) {
    case SDL_GPU_TEXTUREFORMAT_R8_UNORM: COLOR(GL_R8, GL_RED, GL_UNSIGNED_BYTE, 1, true, false, true)
    case SDL_GPU_TEXTUREFORMAT_R8G8_UNORM: COLOR(GL_RG8, GL_RG, GL_UNSIGNED_BYTE, 2, true, false, true)
    case SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM: COLOR(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, true, false, true)
    case SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM:
        f.swapRedBlue = true;
        COLOR(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, true, false, true)
    case SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB: COLOR(GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, true, false, true)
    case SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM_SRGB:
        f.swapRedBlue = true;
        COLOR(GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, true, false, true)
    case SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM:
        COLOR(GL_RGB10_A2, GL_RGBA, GL_UNSIGNED_INT_2_10_10_10_REV, 4, true, false, true)
    case SDL_GPU_TEXTUREFORMAT_R8_SNORM: COLOR(GL_R8_SNORM, GL_RED, GL_BYTE, 1, false, false, true)
    case SDL_GPU_TEXTUREFORMAT_R8G8_SNORM: COLOR(GL_RG8_SNORM, GL_RG, GL_BYTE, 2, false, false, true)
    case SDL_GPU_TEXTUREFORMAT_R8G8B8A8_SNORM: COLOR(GL_RGBA8_SNORM, GL_RGBA, GL_BYTE, 4, false, false, true)
    case SDL_GPU_TEXTUREFORMAT_R16_FLOAT: COLOR(GL_R16F, GL_RED, GL_HALF_FLOAT, 2, false, true, true)
    case SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT: COLOR(GL_RG16F, GL_RG, GL_HALF_FLOAT, 4, false, true, true)
    case SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT: COLOR(GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, 8, false, true, true)
    case SDL_GPU_TEXTUREFORMAT_R32_FLOAT: COLOR(GL_R32F, GL_RED, GL_FLOAT, 4, false, true, false)
    case SDL_GPU_TEXTUREFORMAT_R32G32_FLOAT: COLOR(GL_RG32F, GL_RG, GL_FLOAT, 8, false, true, false)
    case SDL_GPU_TEXTUREFORMAT_R32G32B32A32_FLOAT: COLOR(GL_RGBA32F, GL_RGBA, GL_FLOAT, 16, false, true, false)
    case SDL_GPU_TEXTUREFORMAT_R11G11B10_UFLOAT:
        COLOR(GL_R11F_G11F_B10F, GL_RGB, GL_UNSIGNED_INT_10F_11F_11F_REV, 4, false, true, true)
    case SDL_GPU_TEXTUREFORMAT_R8_UINT: COLOR(GL_R8UI, GL_RED_INTEGER, GL_UNSIGNED_BYTE, 1, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R8G8_UINT: COLOR(GL_RG8UI, GL_RG_INTEGER, GL_UNSIGNED_BYTE, 2, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UINT: COLOR(GL_RGBA8UI, GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, 4, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R16_UINT: COLOR(GL_R16UI, GL_RED_INTEGER, GL_UNSIGNED_SHORT, 2, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R16G16_UINT: COLOR(GL_RG16UI, GL_RG_INTEGER, GL_UNSIGNED_SHORT, 4, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R16G16B16A16_UINT:
        COLOR(GL_RGBA16UI, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, 8, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R32_UINT: COLOR(GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, 4, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R32G32_UINT: COLOR(GL_RG32UI, GL_RG_INTEGER, GL_UNSIGNED_INT, 8, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R32G32B32A32_UINT:
        COLOR(GL_RGBA32UI, GL_RGBA_INTEGER, GL_UNSIGNED_INT, 16, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R8_INT: COLOR(GL_R8I, GL_RED_INTEGER, GL_BYTE, 1, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R8G8_INT: COLOR(GL_RG8I, GL_RG_INTEGER, GL_BYTE, 2, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R8G8B8A8_INT: COLOR(GL_RGBA8I, GL_RGBA_INTEGER, GL_BYTE, 4, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R16_INT: COLOR(GL_R16I, GL_RED_INTEGER, GL_SHORT, 2, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R16G16_INT: COLOR(GL_RG16I, GL_RG_INTEGER, GL_SHORT, 4, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R16G16B16A16_INT: COLOR(GL_RGBA16I, GL_RGBA_INTEGER, GL_SHORT, 8, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R32_INT: COLOR(GL_R32I, GL_RED_INTEGER, GL_INT, 4, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R32G32_INT: COLOR(GL_RG32I, GL_RG_INTEGER, GL_INT, 8, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_R32G32B32A32_INT: COLOR(GL_RGBA32I, GL_RGBA_INTEGER, GL_INT, 16, true, false, false)
    case SDL_GPU_TEXTUREFORMAT_D16_UNORM: DEPTH(GL_DEPTH_COMPONENT16, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, 2, false)
    case SDL_GPU_TEXTUREFORMAT_D24_UNORM: DEPTH(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, 4, false)
    case SDL_GPU_TEXTUREFORMAT_D32_FLOAT: DEPTH(GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, 4, false)
    case SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT:
        DEPTH(GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, 4, true)
    case SDL_GPU_TEXTUREFORMAT_D32_FLOAT_S8_UINT:
        DEPTH(GL_DEPTH32F_STENCIL8, GL_DEPTH_STENCIL, GL_FLOAT_32_UNSIGNED_INT_24_8_REV, 8, true)
    default:
        break;
    }
#undef COLOR
#undef DEPTH
    return f;
}

static bool WEBGL_INTERNAL_IsColorRenderable(WebGLRenderer *renderer, const WebGLFormat *format)
{
    return format->renderable || (format->floatRenderable && renderer->colorBufferFloat);
}

// The most samples a renderbuffer of `format` takes, as GL reports it: 0 when it cannot be multisampled (integer
// formats, or float formats without EXT_color_buffer_float).
static GLint WEBGL_INTERNAL_MaxSamples(WebGLRenderer *renderer, const WebGLFormat *format)
{
    if (!format->depth && !WEBGL_INTERNAL_IsColorRenderable(renderer, format)) {
        return 0;
    }
    // The counts come largest first.
    GLint maxSamples = 0;
    glGetInternalformativ(GL_RENDERBUFFER, format->internalFormat, GL_SAMPLES, 1, &maxSamples);
    return maxSamples;
}

// RGBA <-> BGRA in place, for B8G8R8A8 textures, which WebGL stores as RGBA.
static void WEBGL_INTERNAL_SwapRedBlue(Uint8 *pixels, size_t count)
{
    for (size_t i = 0; i < count; i += 1) {
        Uint8 red = pixels[i * 4];
        pixels[i * 4] = pixels[i * 4 + 2];
        pixels[i * 4 + 2] = red;
    }
}

static GLenum WEBGL_INTERNAL_CompareOp(SDL_GPUCompareOp op)
{
    switch (op) {
    case SDL_GPU_COMPAREOP_NEVER: return GL_NEVER;
    case SDL_GPU_COMPAREOP_LESS: return GL_LESS;
    case SDL_GPU_COMPAREOP_EQUAL: return GL_EQUAL;
    case SDL_GPU_COMPAREOP_LESS_OR_EQUAL: return GL_LEQUAL;
    case SDL_GPU_COMPAREOP_GREATER: return GL_GREATER;
    case SDL_GPU_COMPAREOP_NOT_EQUAL: return GL_NOTEQUAL;
    case SDL_GPU_COMPAREOP_GREATER_OR_EQUAL: return GL_GEQUAL;
    case SDL_GPU_COMPAREOP_ALWAYS: return GL_ALWAYS;
    default: return GL_ALWAYS;
    }
}

static GLenum WEBGL_INTERNAL_StencilOp(SDL_GPUStencilOp op)
{
    switch (op) {
    case SDL_GPU_STENCILOP_KEEP: return GL_KEEP;
    case SDL_GPU_STENCILOP_ZERO: return GL_ZERO;
    case SDL_GPU_STENCILOP_REPLACE: return GL_REPLACE;
    case SDL_GPU_STENCILOP_INCREMENT_AND_CLAMP: return GL_INCR;
    case SDL_GPU_STENCILOP_DECREMENT_AND_CLAMP: return GL_DECR;
    case SDL_GPU_STENCILOP_INVERT: return GL_INVERT;
    case SDL_GPU_STENCILOP_INCREMENT_AND_WRAP: return GL_INCR_WRAP;
    case SDL_GPU_STENCILOP_DECREMENT_AND_WRAP: return GL_DECR_WRAP;
    default: return GL_KEEP;
    }
}

static GLenum WEBGL_INTERNAL_BlendFactor(SDL_GPUBlendFactor factor)
{
    switch (factor) {
    case SDL_GPU_BLENDFACTOR_ZERO: return GL_ZERO;
    case SDL_GPU_BLENDFACTOR_ONE: return GL_ONE;
    case SDL_GPU_BLENDFACTOR_SRC_COLOR: return GL_SRC_COLOR;
    case SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR: return GL_ONE_MINUS_SRC_COLOR;
    case SDL_GPU_BLENDFACTOR_DST_COLOR: return GL_DST_COLOR;
    case SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR: return GL_ONE_MINUS_DST_COLOR;
    case SDL_GPU_BLENDFACTOR_SRC_ALPHA: return GL_SRC_ALPHA;
    case SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA: return GL_ONE_MINUS_SRC_ALPHA;
    case SDL_GPU_BLENDFACTOR_DST_ALPHA: return GL_DST_ALPHA;
    case SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA: return GL_ONE_MINUS_DST_ALPHA;
    case SDL_GPU_BLENDFACTOR_CONSTANT_COLOR: return GL_CONSTANT_COLOR;
    case SDL_GPU_BLENDFACTOR_ONE_MINUS_CONSTANT_COLOR: return GL_ONE_MINUS_CONSTANT_COLOR;
    case SDL_GPU_BLENDFACTOR_SRC_ALPHA_SATURATE: return GL_SRC_ALPHA_SATURATE;
    default: return GL_ONE;
    }
}

static GLenum WEBGL_INTERNAL_BlendOp(SDL_GPUBlendOp op)
{
    switch (op) {
    case SDL_GPU_BLENDOP_ADD: return GL_FUNC_ADD;
    case SDL_GPU_BLENDOP_SUBTRACT: return GL_FUNC_SUBTRACT;
    case SDL_GPU_BLENDOP_REVERSE_SUBTRACT: return GL_FUNC_REVERSE_SUBTRACT;
    case SDL_GPU_BLENDOP_MIN: return GL_MIN;
    case SDL_GPU_BLENDOP_MAX: return GL_MAX;
    default: return GL_FUNC_ADD;
    }
}

static GLenum WEBGL_INTERNAL_AddressMode(SDL_GPUSamplerAddressMode mode)
{
    switch (mode) {
    case SDL_GPU_SAMPLERADDRESSMODE_REPEAT: return GL_REPEAT;
    case SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT: return GL_MIRRORED_REPEAT;
    default: return GL_CLAMP_TO_EDGE;
    }
}

static GLenum WEBGL_INTERNAL_Primitive(SDL_GPUPrimitiveType type)
{
    switch (type) {
    case SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP: return GL_TRIANGLE_STRIP;
    case SDL_GPU_PRIMITIVETYPE_LINELIST: return GL_LINES;
    case SDL_GPU_PRIMITIVETYPE_LINESTRIP: return GL_LINE_STRIP;
    case SDL_GPU_PRIMITIVETYPE_POINTLIST: return GL_POINTS;
    default: return GL_TRIANGLES;
    }
}

static void WEBGL_INTERNAL_VertexFormat(SDL_GPUVertexElementFormat format, WebGLVertexAttribute *attribute)
{
    attribute->normalized = false;
    attribute->integer = false;
#define ATTR(s, t, n, i) attribute->size = s; attribute->type = t; attribute->normalized = n; attribute->integer = i; break;
    switch (format) {
    case SDL_GPU_VERTEXELEMENTFORMAT_INT: ATTR(1, GL_INT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_INT2: ATTR(2, GL_INT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_INT3: ATTR(3, GL_INT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_INT4: ATTR(4, GL_INT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_UINT: ATTR(1, GL_UNSIGNED_INT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_UINT2: ATTR(2, GL_UNSIGNED_INT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_UINT3: ATTR(3, GL_UNSIGNED_INT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_UINT4: ATTR(4, GL_UNSIGNED_INT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_FLOAT: ATTR(1, GL_FLOAT, false, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2: ATTR(2, GL_FLOAT, false, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3: ATTR(3, GL_FLOAT, false, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4: ATTR(4, GL_FLOAT, false, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_BYTE2: ATTR(2, GL_BYTE, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_BYTE4: ATTR(4, GL_BYTE, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_UBYTE2: ATTR(2, GL_UNSIGNED_BYTE, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4: ATTR(4, GL_UNSIGNED_BYTE, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_BYTE2_NORM: ATTR(2, GL_BYTE, true, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_BYTE4_NORM: ATTR(4, GL_BYTE, true, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_UBYTE2_NORM: ATTR(2, GL_UNSIGNED_BYTE, true, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM: ATTR(4, GL_UNSIGNED_BYTE, true, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_SHORT2: ATTR(2, GL_SHORT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_SHORT4: ATTR(4, GL_SHORT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_USHORT2: ATTR(2, GL_UNSIGNED_SHORT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_USHORT4: ATTR(4, GL_UNSIGNED_SHORT, false, true)
    case SDL_GPU_VERTEXELEMENTFORMAT_SHORT2_NORM: ATTR(2, GL_SHORT, true, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_SHORT4_NORM: ATTR(4, GL_SHORT, true, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_USHORT2_NORM: ATTR(2, GL_UNSIGNED_SHORT, true, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_USHORT4_NORM: ATTR(4, GL_UNSIGNED_SHORT, true, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_HALF2: ATTR(2, GL_HALF_FLOAT, false, false)
    case SDL_GPU_VERTEXELEMENTFORMAT_HALF4: ATTR(4, GL_HALF_FLOAT, false, false)
    default: ATTR(4, GL_FLOAT, false, false)
    }
#undef ATTR
}

static GLenum WEBGL_INTERNAL_TextureTarget(SDL_GPUTextureType type)
{
    switch (type) {
    case SDL_GPU_TEXTURETYPE_2D_ARRAY: return GL_TEXTURE_2D_ARRAY;
    case SDL_GPU_TEXTURETYPE_3D: return GL_TEXTURE_3D;
    case SDL_GPU_TEXTURETYPE_CUBE: return GL_TEXTURE_CUBE_MAP;
    default: return GL_TEXTURE_2D;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Cached GL bindings (see WebGLRenderer::attributeStates). Every bind and delete of a buffer, texture or sampler goes
// through these, so the cache never says GL holds what it no longer does; GL unbinds a deleted object everywhere and
// may hand its name to the next one created.

static void WEBGL_INTERNAL_BindBuffer(WebGLRenderer *renderer, const WebGLBuffer *buffer)
{
    glBindBuffer(buffer->target, buffer->buffer);
    if (buffer->target == GL_ARRAY_BUFFER) {
        renderer->arrayBuffer = buffer->buffer;
    }
}

static void WEBGL_INTERNAL_DeleteBuffer(WebGLRenderer *renderer, GLuint buffer)
{
    for (Uint32 location = 0; location < WEBGL_MAX_VERTEX_ATTRIBUTES; location += 1) {
        if (renderer->attributeStates[location].buffer == buffer) {
            renderer->attributeStates[location].known = false;
        }
    }
    if (renderer->arrayBuffer == buffer) {
        renderer->arrayBuffer = 0;
    }
    glDeleteBuffers(1, &buffer);
}

// Binds the texture on the active unit to create, fill or mipmap it.
static void WEBGL_INTERNAL_BindTextureToEdit(WebGLRenderer *renderer, const WebGLTexture *texture)
{
    glBindTexture(texture->target, texture->texture);
    renderer->textureUnits[renderer->activeUnit].target = texture->target;
    renderer->textureUnits[renderer->activeUnit].texture = texture->texture;
}

static void WEBGL_INTERNAL_DeleteTexture(WebGLRenderer *renderer, GLuint texture)
{
    for (Uint32 unit = 0; unit < WEBGL_MAX_TEXTURE_UNITS; unit += 1) {
        if (renderer->textureUnits[unit].texture == texture) {
            renderer->textureUnits[unit].texture = 0;
        }
    }
    glDeleteTextures(1, &texture);
}

static void WEBGL_INTERNAL_DeleteSampler(WebGLRenderer *renderer, GLuint sampler)
{
    for (Uint32 unit = 0; unit < WEBGL_MAX_TEXTURE_UNITS; unit += 1) {
        if (renderer->textureUnits[unit].sampler == sampler) {
            renderer->textureUnits[unit].sampler = 0;
        }
    }
    glDeleteSamplers(1, &sampler);
}

// ---------------------------------------------------------------------------------------------------------------------
// Resources

static SDL_GPUTexture *WEBGL_CreateTexture(SDL_GPURenderer *driverData, const SDL_GPUTextureCreateInfo *createinfo)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    WebGLFormat format = WEBGL_INTERNAL_Format(createinfo->format);
    if (format.internalFormat == 0) {
        SDL_SetError("WebGL: texture format %d is not supported", (int)createinfo->format);
        return NULL;
    }

    WebGLTexture *texture = (WebGLTexture *)SDL_calloc(1, sizeof(WebGLTexture));
    if (!texture) {
        return NULL;
    }
    texture->header.info = *createinfo;
    texture->format = format;
    texture->target = WEBGL_INTERNAL_TextureTarget(createinfo->type);

    if (createinfo->sample_count > SDL_GPU_SAMPLECOUNT_1) {
        const GLsizei samples = SDL_min(1 << createinfo->sample_count, WEBGL_INTERNAL_MaxSamples(renderer, &format));
        glGenRenderbuffers(1, &texture->renderbuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, texture->renderbuffer);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, format.internalFormat, createinfo->width,
                                         createinfo->height);
        return (SDL_GPUTexture *)texture;
    }

    glGenTextures(1, &texture->texture);
    WEBGL_INTERNAL_BindTextureToEdit(renderer, texture);
    const GLsizei levels = createinfo->num_levels > 0 ? (GLsizei)createinfo->num_levels : 1;
    if (texture->target == GL_TEXTURE_2D_ARRAY || texture->target == GL_TEXTURE_3D) {
        glTexStorage3D(texture->target, levels, format.internalFormat, createinfo->width, createinfo->height,
                       createinfo->layer_count_or_depth);
    } else {
        glTexStorage2D(texture->target, levels, format.internalFormat, createinfo->width, createinfo->height);
    }
    // Sampler objects decide the filtering; this only keeps an unsampled texture complete.
    glTexParameteri(texture->target, GL_TEXTURE_MAX_LEVEL, levels - 1);
    if (glGetError() != GL_NO_ERROR) {
        SDL_SetError("WebGL: creating a %ux%u texture of format %d failed", createinfo->width, createinfo->height,
                     (int)createinfo->format);
        WEBGL_INTERNAL_DeleteTexture(renderer, texture->texture);
        SDL_free(texture);
        return NULL;
    }
    return (SDL_GPUTexture *)texture;
}

static void WEBGL_INTERNAL_ForgetFramebuffersOf(WebGLRenderer *renderer, const WebGLTexture *texture)
{
    for (Uint32 i = 0; i < renderer->numFramebuffers;) {
        const WebGLFramebufferKey *key = &renderer->framebuffers[i].key;
        bool uses = (texture->texture && key->depth == texture->texture) ||
                    (texture->renderbuffer && key->depthRenderbuffer == texture->renderbuffer);
        for (Uint32 c = 0; c < key->numColors; c += 1) {
            uses = uses || (texture->texture && key->colors[c] == texture->texture) ||
                   (texture->renderbuffer && key->colorRenderbuffers[c] == texture->renderbuffer);
        }
        if (uses) {
            glDeleteFramebuffers(1, &renderer->framebuffers[i].framebuffer);
            renderer->framebuffers[i] = renderer->framebuffers[--renderer->numFramebuffers];
        } else {
            i += 1;
        }
    }
}

static void WEBGL_INTERNAL_DestroyTexture(WebGLRenderer *renderer, WebGLTexture *texture)
{
    WEBGL_INTERNAL_ForgetFramebuffersOf(renderer, texture);
    if (texture->texture) {
        WEBGL_INTERNAL_DeleteTexture(renderer, texture->texture);
    }
    if (texture->renderbuffer) {
        glDeleteRenderbuffers(1, &texture->renderbuffer);
    }
    SDL_free(texture);
}

static void WEBGL_ReleaseTexture(SDL_GPURenderer *driverData, SDL_GPUTexture *texture)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    if ((WebGLTexture *)texture == renderer->swapchain) {
        return;
    }
    WEBGL_INTERNAL_DestroyTexture(renderer, (WebGLTexture *)texture);
}

static void WEBGL_SetTextureName(SDL_GPURenderer *driverData, SDL_GPUTexture *texture, const char *text)
{
    (void)driverData;
    (void)texture;
    (void)text;
}

static SDL_GPUBuffer *WEBGL_CreateBuffer(SDL_GPURenderer *driverData, SDL_GPUBufferUsageFlags usageFlags, Uint32 size,
                                         const char *debugName)
{
    (void)driverData;
    (void)debugName;
    WebGLBuffer *buffer = (WebGLBuffer *)SDL_calloc(1, sizeof(WebGLBuffer));
    if (!buffer) {
        return NULL;
    }
    buffer->size = size;
    buffer->target = (usageFlags & SDL_GPU_BUFFERUSAGE_INDEX) ? GL_ELEMENT_ARRAY_BUFFER : GL_ARRAY_BUFFER;
    glGenBuffers(1, &buffer->buffer);
    if (buffer->target == GL_ELEMENT_ARRAY_BUFFER) {
        // An index buffer is bound through the vertex array; bind the one draws use so no other loses its indices.
        glBindVertexArray(((WebGLRenderer *)driverData)->vertexArray);
    }
    WEBGL_INTERNAL_BindBuffer((WebGLRenderer *)driverData, buffer);
    glBufferData(buffer->target, size, NULL, GL_DYNAMIC_DRAW);
    return (SDL_GPUBuffer *)buffer;
}

static void WEBGL_ReleaseBuffer(SDL_GPURenderer *driverData, SDL_GPUBuffer *buffer)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    WebGLBuffer *glBuffer = (WebGLBuffer *)buffer;
    if (renderer->indexBuffer == glBuffer) {
        renderer->indexBuffer = NULL;
    }
    for (Uint32 i = 0; i < MAX_VERTEX_BUFFERS; i += 1) {
        if (renderer->vertexBuffers[i] == glBuffer) {
            renderer->vertexBuffers[i] = NULL;
        }
    }
    WEBGL_INTERNAL_DeleteBuffer(renderer, glBuffer->buffer);
    SDL_free(glBuffer);
}

static void WEBGL_SetBufferName(SDL_GPURenderer *driverData, SDL_GPUBuffer *buffer, const char *text)
{
    (void)driverData;
    (void)buffer;
    (void)text;
}

static SDL_GPUTransferBuffer *WEBGL_CreateTransferBuffer(SDL_GPURenderer *driverData, SDL_GPUTransferBufferUsage usage,
                                                         Uint32 size, const char *debugName)
{
    (void)driverData;
    (void)usage;
    (void)debugName;
    WebGLTransferBuffer *transfer = (WebGLTransferBuffer *)SDL_calloc(1, sizeof(WebGLTransferBuffer));
    if (!transfer) {
        return NULL;
    }
    transfer->data = (Uint8 *)SDL_calloc(1, size > 0 ? size : 1);
    if (!transfer->data) {
        SDL_free(transfer);
        return NULL;
    }
    transfer->size = size;
    return (SDL_GPUTransferBuffer *)transfer;
}

static void WEBGL_ReleaseTransferBuffer(SDL_GPURenderer *driverData, SDL_GPUTransferBuffer *transferBuffer)
{
    (void)driverData;
    WebGLTransferBuffer *transfer = (WebGLTransferBuffer *)transferBuffer;
    SDL_free(transfer->data);
    SDL_free(transfer);
}

// Commands run as they are recorded, so whatever a transfer buffer held has been consumed: no cycling needed.
static void *WEBGL_MapTransferBuffer(SDL_GPURenderer *device, SDL_GPUTransferBuffer *transferBuffer, bool cycle)
{
    (void)device;
    (void)cycle;
    return ((WebGLTransferBuffer *)transferBuffer)->data;
}

static void WEBGL_UnmapTransferBuffer(SDL_GPURenderer *device, SDL_GPUTransferBuffer *transferBuffer)
{
    (void)device;
    (void)transferBuffer;
}

static SDL_GPUSampler *WEBGL_CreateSampler(SDL_GPURenderer *driverData, const SDL_GPUSamplerCreateInfo *createinfo)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    WebGLSampler *sampler = (WebGLSampler *)SDL_calloc(1, sizeof(WebGLSampler));
    if (!sampler) {
        return NULL;
    }
    glGenSamplers(1, &sampler->sampler);
    const bool linearMin = createinfo->min_filter == SDL_GPU_FILTER_LINEAR;
    const bool linearMip = createinfo->mipmap_mode == SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
    const GLenum minFilter = linearMin ? (linearMip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR_MIPMAP_NEAREST)
                                       : (linearMip ? GL_NEAREST_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST);
    glSamplerParameteri(sampler->sampler, GL_TEXTURE_MIN_FILTER, minFilter);
    glSamplerParameteri(sampler->sampler, GL_TEXTURE_MAG_FILTER,
                        createinfo->mag_filter == SDL_GPU_FILTER_LINEAR ? GL_LINEAR : GL_NEAREST);
    glSamplerParameteri(sampler->sampler, GL_TEXTURE_WRAP_S, WEBGL_INTERNAL_AddressMode(createinfo->address_mode_u));
    glSamplerParameteri(sampler->sampler, GL_TEXTURE_WRAP_T, WEBGL_INTERNAL_AddressMode(createinfo->address_mode_v));
    glSamplerParameteri(sampler->sampler, GL_TEXTURE_WRAP_R, WEBGL_INTERNAL_AddressMode(createinfo->address_mode_w));
    glSamplerParameterf(sampler->sampler, GL_TEXTURE_MIN_LOD, createinfo->min_lod);
    glSamplerParameterf(sampler->sampler, GL_TEXTURE_MAX_LOD, createinfo->max_lod);
    if (createinfo->enable_compare) {
        glSamplerParameteri(sampler->sampler, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glSamplerParameteri(sampler->sampler, GL_TEXTURE_COMPARE_FUNC,
                            WEBGL_INTERNAL_CompareOp(createinfo->compare_op));
    }
    if (createinfo->enable_anisotropy && renderer->anisotropy) {
        const GLfloat anisotropy = SDL_min(createinfo->max_anisotropy, renderer->maxAnisotropy);
        glSamplerParameterf(sampler->sampler, GL_TEXTURE_MAX_ANISOTROPY_EXT, SDL_max(anisotropy, 1.0f));
    }
    return (SDL_GPUSampler *)sampler;
}

static void WEBGL_ReleaseSampler(SDL_GPURenderer *driverData, SDL_GPUSampler *sampler)
{
    (void)driverData;
    WebGLSampler *glSampler = (WebGLSampler *)sampler;
    WEBGL_INTERNAL_DeleteSampler((WebGLRenderer *)driverData, glSampler->sampler);
    SDL_free(glSampler);
}

static SDL_GPUShader *WEBGL_CreateShader(SDL_GPURenderer *driverData, const SDL_GPUShaderCreateInfo *createinfo)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    if (createinfo->format != SDL_GPU_SHADERFORMAT_GLSL_ES) {
        SDL_SetError("WebGL: shaders must be GLSL ES 3.00 (SDL_GPU_SHADERFORMAT_GLSL_ES)");
        return NULL;
    }
    if (createinfo->num_storage_buffers > 0 || createinfo->num_storage_textures > 0) {
        SDL_SetError("WebGL: shaders cannot use storage buffers or storage textures");
        return NULL;
    }

    const GLenum type = createinfo->stage == SDL_GPU_SHADERSTAGE_VERTEX ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER;
    GLuint shader = glCreateShader(type);
    const GLchar *source = (const GLchar *)createinfo->code;
    const GLint length = (GLint)createinfo->code_size;
    glShaderSource(shader, 1, &source, &length);
    glCompileShader(shader);
    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        SDL_SetError("WebGL: shader compile failed: %s", log);
        SDL_LogError(SDL_LOG_CATEGORY_GPU, "%s", SDL_GetError());
        glDeleteShader(shader);
        return NULL;
    }

    WebGLShader *result = (WebGLShader *)SDL_calloc(1, sizeof(WebGLShader));
    if (!result) {
        glDeleteShader(shader);
        return NULL;
    }
    result->shader = shader;
    result->serial = ++renderer->nextShaderSerial;
    result->stage = createinfo->stage;
    result->numSamplers = createinfo->num_samplers;
    result->numUniformBuffers = createinfo->num_uniform_buffers;
    return (SDL_GPUShader *)result;
}

static void WEBGL_ReleaseShader(SDL_GPURenderer *driverData, SDL_GPUShader *shader)
{
    (void)driverData;
    WebGLShader *glShader = (WebGLShader *)shader;
    // A linked program keeps working after its shaders are deleted; programs are freed with the device.
    glDeleteShader(glShader->shader);
    SDL_free(glShader);
}

// Uniform blocks to their binding points, samplers to their texture units, as tools/spv2gles.py names them.
static void WEBGL_INTERNAL_BindProgramSlots(WebGLProgram *program)
{
    char name[32];
    glUseProgram(program->program);
    for (Uint32 slot = 0; slot < WEBGL_MAX_UNIFORM_SLOTS; slot += 1) {
        SDL_snprintf(name, sizeof(name), "mu_vs_ub%u", slot);
        GLuint index = glGetUniformBlockIndex(program->program, name);
        if (index != GL_INVALID_INDEX) {
            glUniformBlockBinding(program->program, index, slot);
            glGetActiveUniformBlockiv(program->program, index, GL_UNIFORM_BLOCK_DATA_SIZE,
                                      &program->vertexUniformSize[slot]);
        }
        SDL_snprintf(name, sizeof(name), "mu_fs_ub%u", slot);
        index = glGetUniformBlockIndex(program->program, name);
        if (index != GL_INVALID_INDEX) {
            glUniformBlockBinding(program->program, index, WEBGL_FRAGMENT_UNIFORM_BASE + slot);
            glGetActiveUniformBlockiv(program->program, index, GL_UNIFORM_BLOCK_DATA_SIZE,
                                      &program->fragmentUniformSize[slot]);
        }
    }
    for (Uint32 slot = 0; slot < MAX_TEXTURE_SAMPLERS_PER_STAGE; slot += 1) {
        SDL_snprintf(name, sizeof(name), "mu_fs_t%u", slot);
        GLint location = glGetUniformLocation(program->program, name);
        if (location >= 0) {
            glUniform1i(location, (GLint)slot);
        }
        SDL_snprintf(name, sizeof(name), "mu_vs_t%u", slot);
        location = glGetUniformLocation(program->program, name);
        if (location >= 0) {
            glUniform1i(location, (GLint)(WEBGL_VERTEX_UNIT_BASE + slot));
        }
    }
}

static WebGLProgram *WEBGL_INTERNAL_FetchProgram(WebGLRenderer *renderer, const WebGLShader *vertex,
                                                 const WebGLShader *fragment)
{
    for (Uint32 i = 0; i < renderer->numPrograms; i += 1) {
        if (renderer->programs[i]->vertexSerial == vertex->serial &&
            renderer->programs[i]->fragmentSerial == fragment->serial) {
            return renderer->programs[i];
        }
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertex->shader);
    glAttachShader(program, fragment->shader);
    glLinkProgram(program);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[1024];
        glGetProgramInfoLog(program, sizeof(log), NULL, log);
        SDL_SetError("WebGL: program link failed: %s", log);
        SDL_LogError(SDL_LOG_CATEGORY_GPU, "%s", SDL_GetError());
        glDeleteProgram(program);
        return NULL;
    }

    WebGLProgram *result = (WebGLProgram *)SDL_calloc(1, sizeof(WebGLProgram));
    if (!result) {
        glDeleteProgram(program);
        return NULL;
    }
    result->vertexSerial = vertex->serial;
    result->fragmentSerial = fragment->serial;
    result->program = program;
    WEBGL_INTERNAL_BindProgramSlots(result);

    if (renderer->numPrograms == renderer->programCapacity) {
        const Uint32 capacity = renderer->programCapacity ? renderer->programCapacity * 2 : 64;
        WebGLProgram **programs = (WebGLProgram **)SDL_realloc(renderer->programs, capacity * sizeof(*programs));
        if (!programs) {
            glDeleteProgram(program);
            SDL_free(result);
            return NULL;
        }
        renderer->programs = programs;
        renderer->programCapacity = capacity;
    }
    renderer->programs[renderer->numPrograms++] = result;
    return result;
}

static SDL_GPUGraphicsPipeline *WEBGL_CreateGraphicsPipeline(SDL_GPURenderer *driverData,
                                                             const SDL_GPUGraphicsPipelineCreateInfo *createinfo)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    const WebGLShader *vertex = (const WebGLShader *)createinfo->vertex_shader;
    const WebGLShader *fragment = (const WebGLShader *)createinfo->fragment_shader;
    WebGLProgram *program = WEBGL_INTERNAL_FetchProgram(renderer, vertex, fragment);
    if (!program) {
        return NULL;
    }

    WebGLGraphicsPipeline *pipeline = (WebGLGraphicsPipeline *)SDL_calloc(1, sizeof(WebGLGraphicsPipeline));
    if (!pipeline) {
        return NULL;
    }
    pipeline->header.num_vertex_samplers = vertex->numSamplers;
    pipeline->header.num_vertex_uniform_buffers = vertex->numUniformBuffers;
    pipeline->header.num_fragment_samplers = fragment->numSamplers;
    pipeline->header.num_fragment_uniform_buffers = fragment->numUniformBuffers;
    pipeline->program = program;
    pipeline->primitive = WEBGL_INTERNAL_Primitive(createinfo->primitive_type);

    const SDL_GPUVertexInputState *input = &createinfo->vertex_input_state;
    pipeline->numVertexBuffers = SDL_min(input->num_vertex_buffers, (Uint32)MAX_VERTEX_BUFFERS);
    for (Uint32 i = 0; i < pipeline->numVertexBuffers; i += 1) {
        pipeline->vertexBuffers[i] = input->vertex_buffer_descriptions[i];
    }
    pipeline->numAttributes = SDL_min(input->num_vertex_attributes, (Uint32)WEBGL_MAX_VERTEX_ATTRIBUTES);
    for (Uint32 i = 0; i < pipeline->numAttributes; i += 1) {
        const SDL_GPUVertexAttribute *source = &input->vertex_attributes[i];
        WebGLVertexAttribute *attribute = &pipeline->attributes[i];
        attribute->location = source->location;
        attribute->bufferSlot = source->buffer_slot;
        attribute->offset = source->offset;
        WEBGL_INTERNAL_VertexFormat(source->format, attribute);
    }

    pipeline->rasterizer = createinfo->rasterizer_state;
    pipeline->depthStencil = createinfo->depth_stencil_state;
    pipeline->hasColorTarget = createinfo->target_info.num_color_targets > 0;
    if (pipeline->hasColorTarget) {
        // WebGL2 has one blend state for all targets: the first target's applies.
        pipeline->blend = createinfo->target_info.color_target_descriptions[0].blend_state;
    }
    pipeline->alphaToCoverage = createinfo->multisample_state.enable_alpha_to_coverage;
    return (SDL_GPUGraphicsPipeline *)pipeline;
}

static void WEBGL_ReleaseGraphicsPipeline(SDL_GPURenderer *driverData, SDL_GPUGraphicsPipeline *graphicsPipeline)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    if (renderer->pipeline == (WebGLGraphicsPipeline *)graphicsPipeline) {
        renderer->pipeline = NULL;
    }
    SDL_free(graphicsPipeline);
}

static SDL_GPUComputePipeline *WEBGL_CreateComputePipeline(SDL_GPURenderer *driverData,
                                                           const SDL_GPUComputePipelineCreateInfo *createinfo)
{
    (void)driverData;
    (void)createinfo;
    SDL_SetError("WebGL has no compute shaders");
    return NULL;
}

static void WEBGL_ReleaseComputePipeline(SDL_GPURenderer *driverData, SDL_GPUComputePipeline *computePipeline)
{
    (void)driverData;
    (void)computePipeline;
}

// ---------------------------------------------------------------------------------------------------------------------
// Framebuffers

static void WEBGL_INTERNAL_AttachColor(GLenum target, Uint32 index, const WebGLTexture *texture, Uint32 level,
                                       Uint32 layer)
{
    const GLenum attachment = GL_COLOR_ATTACHMENT0 + index;
    if (texture->renderbuffer) {
        glFramebufferRenderbuffer(target, attachment, GL_RENDERBUFFER, texture->renderbuffer);
    } else if (texture->target == GL_TEXTURE_2D_ARRAY || texture->target == GL_TEXTURE_3D) {
        glFramebufferTextureLayer(target, attachment, texture->texture, (GLint)level, (GLint)layer);
    } else if (texture->target == GL_TEXTURE_CUBE_MAP) {
        glFramebufferTexture2D(target, attachment, GL_TEXTURE_CUBE_MAP_POSITIVE_X + layer, texture->texture,
                               (GLint)level);
    } else {
        glFramebufferTexture2D(target, attachment, GL_TEXTURE_2D, texture->texture, (GLint)level);
    }
}

static void WEBGL_INTERNAL_AttachDepth(GLenum target, const WebGLTexture *texture, Uint32 level, Uint32 layer)
{
    const GLenum attachment = texture->format.stencil ? GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT;
    if (texture->renderbuffer) {
        glFramebufferRenderbuffer(target, attachment, GL_RENDERBUFFER, texture->renderbuffer);
    } else if (texture->target == GL_TEXTURE_2D_ARRAY || texture->target == GL_TEXTURE_3D) {
        glFramebufferTextureLayer(target, attachment, texture->texture, (GLint)level, (GLint)layer);
    } else {
        glFramebufferTexture2D(target, attachment, GL_TEXTURE_2D, texture->texture, (GLint)level);
    }
}

// A cached framebuffer for these attachments, bound to GL_FRAMEBUFFER.
static GLuint WEBGL_INTERNAL_FetchFramebuffer(WebGLRenderer *renderer, const WebGLTexture *const *colors,
                                              const Uint32 *levels, const Uint32 *layers, Uint32 numColors,
                                              const WebGLTexture *depth, Uint32 depthLevel, Uint32 depthLayer)
{
    WebGLFramebufferKey key;
    SDL_zero(key);
    key.numColors = numColors;
    for (Uint32 i = 0; i < numColors; i += 1) {
        key.colors[i] = colors[i]->texture;
        key.colorRenderbuffers[i] = colors[i]->renderbuffer;
        key.colorLevels[i] = levels[i];
        key.colorLayers[i] = layers[i];
    }
    if (depth) {
        key.depth = depth->texture;
        key.depthRenderbuffer = depth->renderbuffer;
        key.depthLevel = depthLevel;
        key.depthLayer = depthLayer;
    }

    renderer->framebufferUse += 1;
    for (Uint32 i = 0; i < renderer->numFramebuffers; i += 1) {
        if (SDL_memcmp(&renderer->framebuffers[i].key, &key, sizeof(key)) == 0) {
            renderer->framebuffers[i].lastUse = renderer->framebufferUse;
            glBindFramebuffer(GL_FRAMEBUFFER, renderer->framebuffers[i].framebuffer);
            return renderer->framebuffers[i].framebuffer;
        }
    }

    Uint32 slot = renderer->numFramebuffers;
    if (slot == WEBGL_MAX_FRAMEBUFFERS) {
        slot = 0;
        for (Uint32 i = 1; i < WEBGL_MAX_FRAMEBUFFERS; i += 1) {
            if (renderer->framebuffers[i].lastUse < renderer->framebuffers[slot].lastUse) {
                slot = i;
            }
        }
        glDeleteFramebuffers(1, &renderer->framebuffers[slot].framebuffer);
    } else {
        renderer->numFramebuffers += 1;
    }

    GLuint framebuffer = 0;
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    GLenum drawBuffers[MAX_COLOR_TARGET_BINDINGS];
    for (Uint32 i = 0; i < numColors; i += 1) {
        WEBGL_INTERNAL_AttachColor(GL_FRAMEBUFFER, i, colors[i], levels[i], layers[i]);
        drawBuffers[i] = GL_COLOR_ATTACHMENT0 + i;
    }
    if (depth) {
        WEBGL_INTERNAL_AttachDepth(GL_FRAMEBUFFER, depth, depthLevel, depthLayer);
    }
    glDrawBuffers((GLsizei)numColors, numColors ? drawBuffers : NULL);
    if (numColors == 0) {
        const GLenum none = GL_NONE;
        glDrawBuffers(1, &none);
        glReadBuffer(GL_NONE);
    }
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        SDL_LogError(SDL_LOG_CATEGORY_GPU, "WebGL: incomplete framebuffer (0x%x)", status);
    }

    renderer->framebuffers[slot].key = key;
    renderer->framebuffers[slot].framebuffer = framebuffer;
    renderer->framebuffers[slot].lastUse = renderer->framebufferUse;
    return framebuffer;
}

// A single-target framebuffer of `texture` (level, layer). Fetching binds GL_FRAMEBUFFER, so fetch both of a copy's
// framebuffers before binding them to GL_READ_FRAMEBUFFER and GL_DRAW_FRAMEBUFFER.
static GLuint WEBGL_INTERNAL_TextureFramebuffer(WebGLRenderer *renderer, const WebGLTexture *texture, Uint32 level,
                                                Uint32 layer)
{
    if (texture->format.depth) {
        return WEBGL_INTERNAL_FetchFramebuffer(renderer, NULL, NULL, NULL, 0, texture, level, layer);
    }
    return WEBGL_INTERNAL_FetchFramebuffer(renderer, &texture, &level, &layer, 1, NULL, 0, 0);
}

static void WEBGL_INTERNAL_BindCopyFramebuffers(WebGLRenderer *renderer, const WebGLTexture *source, Uint32 sourceLevel,
                                                Uint32 sourceLayer, const WebGLTexture *destination,
                                                Uint32 destinationLevel, Uint32 destinationLayer)
{
    const GLuint read = WEBGL_INTERNAL_TextureFramebuffer(renderer, source, sourceLevel, sourceLayer);
    const GLuint draw = WEBGL_INTERNAL_TextureFramebuffer(renderer, destination, destinationLevel, destinationLayer);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, read);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw);
}

// ---------------------------------------------------------------------------------------------------------------------
// Pipeline state

// The capabilities only pipeline binds switch, cached like the bindings (see WebGLRenderer::knownCapabilities).
typedef enum WebGLCapability
{
    WEBGL_CAPABILITY_CULL_FACE,
    WEBGL_CAPABILITY_POLYGON_OFFSET_FILL,
    WEBGL_CAPABILITY_DEPTH_TEST,
    WEBGL_CAPABILITY_STENCIL_TEST,
    WEBGL_CAPABILITY_BLEND,
    WEBGL_CAPABILITY_SAMPLE_ALPHA_TO_COVERAGE,
    WEBGL_CAPABILITY_COUNT
} WebGLCapability;

static const GLenum WEBGL_INTERNAL_CapabilityEnums[WEBGL_CAPABILITY_COUNT] = {
    GL_CULL_FACE, GL_POLYGON_OFFSET_FILL, GL_DEPTH_TEST, GL_STENCIL_TEST, GL_BLEND, GL_SAMPLE_ALPHA_TO_COVERAGE,
};

static void WEBGL_INTERNAL_SetCapability(WebGLRenderer *renderer, WebGLCapability capability, bool enabled)
{
    const Uint32 bit = 1u << capability;
    const bool known = (renderer->knownCapabilities & bit) != 0;
    if (known && ((renderer->enabledCapabilities & bit) != 0) == enabled) {
        return;
    }
    if (enabled) {
        glEnable(WEBGL_INTERNAL_CapabilityEnums[capability]);
        renderer->enabledCapabilities |= bit;
    } else {
        glDisable(WEBGL_INTERNAL_CapabilityEnums[capability]);
        renderer->enabledCapabilities &= ~bit;
    }
    renderer->knownCapabilities |= bit;
}

static void WEBGL_INTERNAL_ApplyRasterizer(WebGLRenderer *renderer, const SDL_GPURasterizerState *rasterizer)
{
    const bool cull = rasterizer->cull_mode != SDL_GPU_CULLMODE_NONE;
    WEBGL_INTERNAL_SetCapability(renderer, WEBGL_CAPABILITY_CULL_FACE, cull);
    if (cull) {
        glCullFace(rasterizer->cull_mode == SDL_GPU_CULLMODE_FRONT ? GL_FRONT : GL_BACK);
    }
    // The shaders flip Y, which mirrors the winding GL sees.
    glFrontFace(rasterizer->front_face == SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE ? GL_CW : GL_CCW);
    WEBGL_INTERNAL_SetCapability(renderer, WEBGL_CAPABILITY_POLYGON_OFFSET_FILL, rasterizer->enable_depth_bias);
    if (rasterizer->enable_depth_bias) {
        glPolygonOffset(rasterizer->depth_bias_slope_factor, rasterizer->depth_bias_constant_factor);
    }
}

static void WEBGL_INTERNAL_ApplyDepthStencil(WebGLRenderer *renderer, const SDL_GPUDepthStencilState *state)
{
    WEBGL_INTERNAL_SetCapability(renderer, WEBGL_CAPABILITY_DEPTH_TEST, state->enable_depth_test);
    if (state->enable_depth_test) {
        glDepthFunc(WEBGL_INTERNAL_CompareOp(state->compare_op));
    }
    glDepthMask(state->enable_depth_write ? GL_TRUE : GL_FALSE);

    WEBGL_INTERNAL_SetCapability(renderer, WEBGL_CAPABILITY_STENCIL_TEST, state->enable_stencil_test);
    if (!state->enable_stencil_test) {
        return;
    }
    const SDL_GPUStencilOpState *front = &state->front_stencil_state;
    const SDL_GPUStencilOpState *back = &state->back_stencil_state;
    // The flipped winding swaps which faces GL calls front.
    glStencilFuncSeparate(GL_BACK, WEBGL_INTERNAL_CompareOp(front->compare_op), renderer->stencilReference,
                          state->compare_mask);
    glStencilOpSeparate(GL_BACK, WEBGL_INTERNAL_StencilOp(front->fail_op),
                        WEBGL_INTERNAL_StencilOp(front->depth_fail_op), WEBGL_INTERNAL_StencilOp(front->pass_op));
    glStencilFuncSeparate(GL_FRONT, WEBGL_INTERNAL_CompareOp(back->compare_op), renderer->stencilReference,
                          state->compare_mask);
    glStencilOpSeparate(GL_FRONT, WEBGL_INTERNAL_StencilOp(back->fail_op),
                        WEBGL_INTERNAL_StencilOp(back->depth_fail_op), WEBGL_INTERNAL_StencilOp(back->pass_op));
    glStencilMask(state->write_mask);
}

static void WEBGL_INTERNAL_ApplyBlend(WebGLRenderer *renderer, const WebGLGraphicsPipeline *pipeline)
{
    const SDL_GPUColorTargetBlendState *blend = &pipeline->blend;
    const bool blending = pipeline->hasColorTarget && blend->enable_blend;
    WEBGL_INTERNAL_SetCapability(renderer, WEBGL_CAPABILITY_BLEND, blending);
    if (blending) {
        glBlendFuncSeparate(WEBGL_INTERNAL_BlendFactor(blend->src_color_blendfactor),
                            WEBGL_INTERNAL_BlendFactor(blend->dst_color_blendfactor),
                            WEBGL_INTERNAL_BlendFactor(blend->src_alpha_blendfactor),
                            WEBGL_INTERNAL_BlendFactor(blend->dst_alpha_blendfactor));
        glBlendEquationSeparate(WEBGL_INTERNAL_BlendOp(blend->color_blend_op),
                                WEBGL_INTERNAL_BlendOp(blend->alpha_blend_op));
    }
    if (pipeline->hasColorTarget && blend->enable_color_write_mask) {
        const SDL_GPUColorComponentFlags mask = blend->color_write_mask;
        glColorMask((mask & SDL_GPU_COLORCOMPONENT_R) != 0, (mask & SDL_GPU_COLORCOMPONENT_G) != 0,
                    (mask & SDL_GPU_COLORCOMPONENT_B) != 0, (mask & SDL_GPU_COLORCOMPONENT_A) != 0);
    } else {
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    }
    WEBGL_INTERNAL_SetCapability(renderer, WEBGL_CAPABILITY_SAMPLE_ALPHA_TO_COVERAGE, pipeline->alphaToCoverage);
}

// ---------------------------------------------------------------------------------------------------------------------
// Command buffers and render passes

static SDL_GPUCommandBuffer *WEBGL_AcquireCommandBuffer(SDL_GPURenderer *driverData)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    WebGLCommandBuffer *commandBuffer;
    if (renderer->numFreeCommandBuffers > 0) {
        commandBuffer = renderer->freeCommandBuffers[--renderer->numFreeCommandBuffers];
        SDL_zerop(commandBuffer);
    } else {
        commandBuffer = (WebGLCommandBuffer *)SDL_calloc(1, sizeof(WebGLCommandBuffer));
        if (!commandBuffer) {
            return NULL;
        }
    }
    commandBuffer->renderer = renderer;
    return (SDL_GPUCommandBuffer *)commandBuffer;
}

static void WEBGL_INTERNAL_RecycleCommandBuffer(WebGLRenderer *renderer, WebGLCommandBuffer *commandBuffer)
{
    if (renderer->numFreeCommandBuffers == renderer->freeCommandBufferCapacity) {
        const Uint32 capacity = renderer->freeCommandBufferCapacity ? renderer->freeCommandBufferCapacity * 2 : 8;
        WebGLCommandBuffer **pool =
            (WebGLCommandBuffer **)SDL_realloc(renderer->freeCommandBuffers, capacity * sizeof(*pool));
        if (!pool) {
            SDL_free(commandBuffer);
            return;
        }
        renderer->freeCommandBuffers = pool;
        renderer->freeCommandBufferCapacity = capacity;
    }
    renderer->freeCommandBuffers[renderer->numFreeCommandBuffers++] = commandBuffer;
}

static void WEBGL_InsertDebugLabel(SDL_GPUCommandBuffer *commandBuffer, const char *text)
{
    (void)commandBuffer;
    (void)text;
}

static void WEBGL_PushDebugGroup(SDL_GPUCommandBuffer *commandBuffer, const char *name)
{
    (void)commandBuffer;
    (void)name;
}

static void WEBGL_PopDebugGroup(SDL_GPUCommandBuffer *commandBuffer)
{
    (void)commandBuffer;
}

// Clearing needs every write mask open and no scissor; the next pipeline bind sets them again.
static void WEBGL_INTERNAL_OpenWriteMasks(void)
{
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glStencilMask(0xFF);
}

static void WEBGL_INTERNAL_ClearColor(Uint32 index, const WebGLTexture *texture, SDL_FColor color)
{
    const GLenum format = texture->format.format;
    if (format == GL_RED_INTEGER || format == GL_RG_INTEGER || format == GL_RGBA_INTEGER) {
        const bool isSigned = texture->format.type == GL_BYTE || texture->format.type == GL_SHORT ||
                              texture->format.type == GL_INT;
        if (isSigned) {
            const GLint value[4] = { (GLint)color.r, (GLint)color.g, (GLint)color.b, (GLint)color.a };
            glClearBufferiv(GL_COLOR, (GLint)index, value);
        } else {
            const GLuint value[4] = { (GLuint)color.r, (GLuint)color.g, (GLuint)color.b, (GLuint)color.a };
            glClearBufferuiv(GL_COLOR, (GLint)index, value);
        }
        return;
    }
    const GLfloat value[4] = { color.r, color.g, color.b, color.a };
    glClearBufferfv(GL_COLOR, (GLint)index, value);
}

static void WEBGL_BeginRenderPass(SDL_GPUCommandBuffer *commandBuffer, const SDL_GPUColorTargetInfo *colorTargetInfos,
                                  Uint32 numColorTargets, const SDL_GPUDepthStencilTargetInfo *depthStencilTargetInfo)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    const WebGLTexture *colors[MAX_COLOR_TARGET_BINDINGS];
    Uint32 levels[MAX_COLOR_TARGET_BINDINGS];
    Uint32 layers[MAX_COLOR_TARGET_BINDINGS];
    const WebGLTexture *depth = depthStencilTargetInfo ? (const WebGLTexture *)depthStencilTargetInfo->texture : NULL;

    renderer->numResolves = 0;
    for (Uint32 i = 0; i < numColorTargets; i += 1) {
        const SDL_GPUColorTargetInfo *info = &colorTargetInfos[i];
        colors[i] = (const WebGLTexture *)info->texture;
        levels[i] = info->mip_level;
        layers[i] = info->layer_or_depth_plane;
        if ((info->store_op == SDL_GPU_STOREOP_RESOLVE || info->store_op == SDL_GPU_STOREOP_RESOLVE_AND_STORE) &&
            info->resolve_texture) {
            WebGLPendingResolve *resolve = &renderer->resolves[renderer->numResolves++];
            resolve->source = (WebGLTexture *)info->texture;
            resolve->destination = info->resolve_texture;
            resolve->level = info->resolve_mip_level;
            resolve->layer = info->resolve_layer;
        }
    }

    const Uint32 depthLevel = depthStencilTargetInfo ? depthStencilTargetInfo->mip_level : 0;
    const Uint32 depthLayer = depthStencilTargetInfo ? depthStencilTargetInfo->layer : 0;
    const WebGLTexture *sizeSource = numColorTargets > 0 ? colors[0] : depth;
    const Uint32 level = numColorTargets > 0 ? levels[0] : depthLevel;
    renderer->passWidth = SDL_max(sizeSource->header.info.width >> level, 1u);
    renderer->passHeight = SDL_max(sizeSource->header.info.height >> level, 1u);

    WEBGL_INTERNAL_FetchFramebuffer(renderer, colors, levels, layers, numColorTargets, depth, depthLevel, depthLayer);
    WEBGL_INTERNAL_OpenWriteMasks();
    for (Uint32 i = 0; i < numColorTargets; i += 1) {
        if (colorTargetInfos[i].load_op == SDL_GPU_LOADOP_CLEAR) {
            WEBGL_INTERNAL_ClearColor(i, colors[i], colorTargetInfos[i].clear_color);
        }
    }
    if (depthStencilTargetInfo) {
        const bool clearDepth = depthStencilTargetInfo->load_op == SDL_GPU_LOADOP_CLEAR;
        const bool clearStencil = depth->format.stencil && depthStencilTargetInfo->stencil_load_op == SDL_GPU_LOADOP_CLEAR;
        if (clearDepth && clearStencil) {
            glClearBufferfi(GL_DEPTH_STENCIL, 0, depthStencilTargetInfo->clear_depth,
                            depthStencilTargetInfo->clear_stencil);
        } else if (clearDepth) {
            glClearBufferfv(GL_DEPTH, 0, &depthStencilTargetInfo->clear_depth);
        } else if (clearStencil) {
            const GLint stencil = depthStencilTargetInfo->clear_stencil;
            glClearBufferiv(GL_STENCIL, 0, &stencil);
        }
    }

    glEnable(GL_SCISSOR_TEST);
    glViewport(0, 0, (GLsizei)renderer->passWidth, (GLsizei)renderer->passHeight);
    glDepthRangef(0.0f, 1.0f);
    glScissor(0, 0, (GLsizei)renderer->passWidth, (GLsizei)renderer->passHeight);
    renderer->inRenderPass = true;
    renderer->pipeline = NULL;
    renderer->indexBuffer = NULL;
    SDL_zeroa(renderer->vertexBuffers);
}

static void WEBGL_INTERNAL_ResolveInto(WebGLRenderer *renderer, const WebGLPendingResolve *resolve)
{
    const WebGLTexture *destination = (const WebGLTexture *)resolve->destination;
    const Uint32 width = resolve->source->header.info.width;
    const Uint32 height = resolve->source->header.info.height;
    WEBGL_INTERNAL_BindCopyFramebuffers(renderer, resolve->source, 0, 0, destination, resolve->level, resolve->layer);
    glDisable(GL_SCISSOR_TEST);
    glBlitFramebuffer(0, 0, (GLint)width, (GLint)height, 0, 0, (GLint)width, (GLint)height, GL_COLOR_BUFFER_BIT,
                      GL_NEAREST);
}

static void WEBGL_EndRenderPass(SDL_GPUCommandBuffer *commandBuffer)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    for (Uint32 i = 0; i < renderer->numResolves; i += 1) {
        WEBGL_INTERNAL_ResolveInto(renderer, &renderer->resolves[i]);
    }
    renderer->numResolves = 0;
    renderer->inRenderPass = false;
    renderer->pipeline = NULL;
}

static void WEBGL_BindGraphicsPipeline(SDL_GPUCommandBuffer *commandBuffer, SDL_GPUGraphicsPipeline *graphicsPipeline)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    WebGLGraphicsPipeline *pipeline = (WebGLGraphicsPipeline *)graphicsPipeline;
    if (renderer->pipeline == pipeline) {
        return;
    }
    const WebGLProgram *previous = renderer->pipeline ? renderer->pipeline->program : NULL;
    renderer->pipeline = pipeline;
    if (previous != pipeline->program) {
        glUseProgram(pipeline->program->program);
    }
    WEBGL_INTERNAL_ApplyRasterizer(renderer, &pipeline->rasterizer);
    WEBGL_INTERNAL_ApplyDepthStencil(renderer, &pipeline->depthStencil);
    WEBGL_INTERNAL_ApplyBlend(renderer, pipeline);
    // SDL keeps a slot's uniform data across pipelines, and so do the binding points' buffers: the new program reads
    // them as they are (WEBGL_INTERNAL_ReplaceUniformSlot pads them again if its block is larger).
}

static void WEBGL_SetViewport(SDL_GPUCommandBuffer *commandBuffer, const SDL_GPUViewport *viewport)
{
    (void)commandBuffer;
    glViewport((GLint)viewport->x, (GLint)viewport->y, (GLsizei)viewport->w, (GLsizei)viewport->h);
    glDepthRangef(viewport->min_depth, viewport->max_depth);
}

static void WEBGL_SetScissor(SDL_GPUCommandBuffer *commandBuffer, const SDL_Rect *scissor)
{
    (void)commandBuffer;
    glScissor(scissor->x, scissor->y, scissor->w, scissor->h);
}

static void WEBGL_SetBlendConstants(SDL_GPUCommandBuffer *commandBuffer, SDL_FColor blendConstants)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    renderer->blendConstants = blendConstants;
    glBlendColor(blendConstants.r, blendConstants.g, blendConstants.b, blendConstants.a);
}

static void WEBGL_SetStencilReference(SDL_GPUCommandBuffer *commandBuffer, Uint8 reference)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    renderer->stencilReference = reference;
    if (renderer->pipeline) {
        WEBGL_INTERNAL_ApplyDepthStencil(renderer, &renderer->pipeline->depthStencil);
    }
}

static void WEBGL_BindVertexBuffers(SDL_GPUCommandBuffer *commandBuffer, Uint32 firstSlot,
                                    const SDL_GPUBufferBinding *bindings, Uint32 numBindings)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    for (Uint32 i = 0; i < numBindings; i += 1) {
        renderer->vertexBindings[firstSlot + i] = bindings[i];
        renderer->vertexBuffers[firstSlot + i] = (WebGLBuffer *)bindings[i].buffer;
    }
}

static void WEBGL_BindIndexBuffer(SDL_GPUCommandBuffer *commandBuffer, const SDL_GPUBufferBinding *binding,
                                  SDL_GPUIndexElementSize indexElementSize)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    renderer->indexBuffer = (WebGLBuffer *)binding->buffer;
    renderer->indexOffset = binding->offset;
    renderer->indexType = indexElementSize == SDL_GPU_INDEXELEMENTSIZE_32BIT ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT;
    renderer->indexSize = indexElementSize == SDL_GPU_INDEXELEMENTSIZE_32BIT ? 4 : 2;
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, renderer->indexBuffer->buffer);
}

static void WEBGL_INTERNAL_BindSamplers(WebGLRenderer *renderer, Uint32 unitBase, Uint32 firstSlot,
                                        const SDL_GPUTextureSamplerBinding *bindings, Uint32 numBindings)
{
    for (Uint32 i = 0; i < numBindings; i += 1) {
        const WebGLTexture *texture = (const WebGLTexture *)bindings[i].texture;
        const WebGLSampler *sampler = (const WebGLSampler *)bindings[i].sampler;
        const Uint32 unit = unitBase + firstSlot + i;
        if (unit >= WEBGL_MAX_TEXTURE_UNITS) {
            continue;
        }
        WebGLTextureUnit *state = &renderer->textureUnits[unit];
        if (state->texture != texture->texture || state->target != texture->target) {
            if (renderer->activeUnit != unit) {
                glActiveTexture(GL_TEXTURE0 + unit);
                renderer->activeUnit = unit;
            }
            glBindTexture(texture->target, texture->texture);
            state->target = texture->target;
            state->texture = texture->texture;
        }
        if (state->sampler != sampler->sampler) {
            glBindSampler(unit, sampler->sampler);
            state->sampler = sampler->sampler;
        }
    }
}

static void WEBGL_BindVertexSamplers(SDL_GPUCommandBuffer *commandBuffer, Uint32 firstSlot,
                                     const SDL_GPUTextureSamplerBinding *textureSamplerBindings, Uint32 numBindings)
{
    WEBGL_INTERNAL_BindSamplers(((WebGLCommandBuffer *)commandBuffer)->renderer, WEBGL_VERTEX_UNIT_BASE, firstSlot, textureSamplerBindings, numBindings);
}

static void WEBGL_BindFragmentSamplers(SDL_GPUCommandBuffer *commandBuffer, Uint32 firstSlot,
                                       const SDL_GPUTextureSamplerBinding *textureSamplerBindings, Uint32 numBindings)
{
    WEBGL_INTERNAL_BindSamplers(((WebGLCommandBuffer *)commandBuffer)->renderer, 0, firstSlot, textureSamplerBindings, numBindings);
}

static void WEBGL_BindVertexStorageTextures(SDL_GPUCommandBuffer *commandBuffer, Uint32 firstSlot,
                                            SDL_GPUTexture *const *storageTextures, Uint32 numBindings)
{
    (void)commandBuffer;
    (void)firstSlot;
    (void)storageTextures;
    (void)numBindings;
    SDL_LogError(SDL_LOG_CATEGORY_GPU, "WebGL has no storage textures");
}

static void WEBGL_BindVertexStorageBuffers(SDL_GPUCommandBuffer *commandBuffer, Uint32 firstSlot,
                                           SDL_GPUBuffer *const *storageBuffers, Uint32 numBindings)
{
    (void)commandBuffer;
    (void)firstSlot;
    (void)storageBuffers;
    (void)numBindings;
    SDL_LogError(SDL_LOG_CATEGORY_GPU, "WebGL has no storage buffers");
}

static void WEBGL_BindFragmentStorageTextures(SDL_GPUCommandBuffer *commandBuffer, Uint32 firstSlot,
                                              SDL_GPUTexture *const *storageTextures, Uint32 numBindings)
{
    WEBGL_BindVertexStorageTextures(commandBuffer, firstSlot, storageTextures, numBindings);
}

static void WEBGL_BindFragmentStorageBuffers(SDL_GPUCommandBuffer *commandBuffer, Uint32 firstSlot,
                                             SDL_GPUBuffer *const *storageBuffers, Uint32 numBindings)
{
    WEBGL_BindVertexStorageBuffers(commandBuffer, firstSlot, storageBuffers, numBindings);
}

static void WEBGL_INTERNAL_StoreUniforms(WebGLUniformSlot *slot, const void *data, Uint32 length)
{
    if (length > slot->capacity) {
        Uint8 *grown = (Uint8 *)SDL_realloc(slot->data, length);
        if (!grown) {
            return;
        }
        slot->data = grown;
        slot->capacity = length;
    }
    SDL_memcpy(slot->data, data, length);
    slot->length = length;
    slot->dirty = true;
}

static void WEBGL_PushVertexUniformData(SDL_GPUCommandBuffer *commandBuffer, Uint32 slotIndex, const void *data,
                                        Uint32 length)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    WEBGL_INTERNAL_StoreUniforms(&renderer->vertexUniforms[slotIndex], data, length);
}

static void WEBGL_PushFragmentUniformData(SDL_GPUCommandBuffer *commandBuffer, Uint32 slotIndex, const void *data,
                                          Uint32 length)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    WEBGL_INTERNAL_StoreUniforms(&renderer->fragmentUniforms[slotIndex], data, length);
}

// A slot the draw binds: its program block size, or 0 when the program has no such block or nothing was pushed.
static Uint32 WEBGL_INTERNAL_UniformBindSize(const WebGLUniformSlot *slot, GLint blockSize)
{
    return (blockSize > 0 && slot->length > 0) ? SDL_max((Uint32)blockSize, slot->length) : 0;
}

// A changed slot's data, padded to the program's block size, replaces the whole buffer of its binding point.
static void WEBGL_INTERNAL_ReplaceUniformSlot(WebGLRenderer *renderer, WebGLUniformSlot *slot, GLuint bindingPoint,
                                              GLint blockSize)
{
    const Uint32 size = WEBGL_INTERNAL_UniformBindSize(slot, blockSize);
    if (size == 0 || (!slot->dirty && size <= renderer->uniformBufferSizes[bindingPoint])) {
        return;
    }
    const void *data = slot->data;
    if (size > slot->length) {
        if (size > renderer->uniformScratchSize) {
            Uint8 *grown = (Uint8 *)SDL_realloc(renderer->uniformScratch, size);
            if (!grown) {
                return;
            }
            renderer->uniformScratch = grown;
            renderer->uniformScratchSize = size;
        }
        SDL_memcpy(renderer->uniformScratch, slot->data, slot->length);
        SDL_memset(renderer->uniformScratch + slot->length, 0, size - slot->length);
        data = renderer->uniformScratch;
    }
    glBindBuffer(GL_UNIFORM_BUFFER, renderer->uniformBuffers[bindingPoint]);
    glBufferData(GL_UNIFORM_BUFFER, size, data, GL_DYNAMIC_DRAW);
    renderer->uniformBufferSizes[bindingPoint] = size;
    slot->dirty = false;
}

static void WEBGL_INTERNAL_BindUniforms(WebGLRenderer *renderer)
{
    const WebGLProgram *program = renderer->pipeline->program;
    for (Uint32 slot = 0; slot < WEBGL_MAX_UNIFORM_SLOTS; slot += 1) {
        WEBGL_INTERNAL_ReplaceUniformSlot(renderer, &renderer->vertexUniforms[slot], slot,
                                          program->vertexUniformSize[slot]);
        WEBGL_INTERNAL_ReplaceUniformSlot(renderer, &renderer->fragmentUniforms[slot],
                                          WEBGL_FRAGMENT_UNIFORM_BASE + slot, program->fragmentUniformSize[slot]);
    }
}

// Points the attribute's location at `buffer`, calling GL only for what differs from what the location has.
static void WEBGL_INTERNAL_SetAttribute(WebGLRenderer *renderer, const WebGLVertexAttribute *attribute, GLuint buffer,
                                        GLsizei stride, intptr_t offset, GLuint divisor)
{
    WebGLAttributeState *state = &renderer->attributeStates[attribute->location];
    const bool samePointer = state->known && state->buffer == buffer && state->offset == offset &&
                             state->stride == stride && state->size == attribute->size &&
                             state->type == attribute->type && state->integer == attribute->integer &&
                             state->normalized == attribute->normalized;
    if (!samePointer) {
        if (renderer->arrayBuffer != buffer) {
            glBindBuffer(GL_ARRAY_BUFFER, buffer);
            renderer->arrayBuffer = buffer;
        }
        if (attribute->integer) {
            glVertexAttribIPointer(attribute->location, attribute->size, attribute->type, stride, (const void *)offset);
        } else {
            glVertexAttribPointer(attribute->location, attribute->size, attribute->type, attribute->normalized, stride,
                                  (const void *)offset);
        }
    }
    if (!state->known || state->divisor != divisor) {
        glVertexAttribDivisor(attribute->location, divisor);
    }
    *state = (WebGLAttributeState){ .known = true, .integer = attribute->integer, .normalized = attribute->normalized,
                                    .size = attribute->size, .type = attribute->type, .stride = stride,
                                    .buffer = buffer, .divisor = divisor, .offset = offset };
}

// The pipeline's attributes from the bound vertex buffers, moved by `vertexOffset` vertices and `firstInstance`
// instances, since WebGL2 has neither base vertex nor base instance.
static void WEBGL_INTERNAL_BindAttributes(WebGLRenderer *renderer, Sint32 vertexOffset, Uint32 firstInstance)
{
    const WebGLGraphicsPipeline *pipeline = renderer->pipeline;
    Uint32 enabled = 0;
    for (Uint32 i = 0; i < pipeline->numAttributes; i += 1) {
        const WebGLVertexAttribute *attribute = &pipeline->attributes[i];
        const SDL_GPUVertexBufferDescription *description = NULL;
        for (Uint32 b = 0; b < pipeline->numVertexBuffers; b += 1) {
            if (pipeline->vertexBuffers[b].slot == attribute->bufferSlot) {
                description = &pipeline->vertexBuffers[b];
                break;
            }
        }
        const WebGLBuffer *buffer = renderer->vertexBuffers[attribute->bufferSlot];
        if (!description || !buffer || attribute->location >= WEBGL_MAX_VERTEX_ATTRIBUTES) {
            continue;
        }
        const bool perInstance = description->input_rate == SDL_GPU_VERTEXINPUTRATE_INSTANCE;
        const Sint64 shift = perInstance ? (Sint64)firstInstance : (Sint64)vertexOffset;
        const Sint64 offset = (Sint64)renderer->vertexBindings[attribute->bufferSlot].offset + attribute->offset +
                              shift * description->pitch;
        WEBGL_INTERNAL_SetAttribute(renderer, attribute, buffer->buffer, (GLsizei)description->pitch, (intptr_t)offset,
                                    perInstance ? 1 : 0);
        enabled |= 1u << attribute->location;
    }
    const Uint32 changed = enabled ^ renderer->enabledAttributes;
    for (Uint32 location = 0; location < WEBGL_MAX_VERTEX_ATTRIBUTES; location += 1) {
        if (changed & (1u << location)) {
            if (enabled & (1u << location)) {
                glEnableVertexAttribArray(location);
            } else {
                glDisableVertexAttribArray(location);
            }
        }
    }
    renderer->enabledAttributes = enabled;
}

static void WEBGL_DrawIndexedPrimitives(SDL_GPUCommandBuffer *commandBuffer, Uint32 numIndices, Uint32 numInstances,
                                        Uint32 firstIndex, Sint32 vertexOffset, Uint32 firstInstance)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    if (!renderer->pipeline || !renderer->indexBuffer) {
        return;
    }
    WEBGL_INTERNAL_BindUniforms(renderer);
    WEBGL_INTERNAL_BindAttributes(renderer, vertexOffset, firstInstance);
    const intptr_t offset = (intptr_t)renderer->indexOffset + (intptr_t)firstIndex * renderer->indexSize;
    glDrawElementsInstanced(renderer->pipeline->primitive, (GLsizei)numIndices, renderer->indexType,
                            (const void *)offset, (GLsizei)numInstances);
}

static void WEBGL_DrawPrimitives(SDL_GPUCommandBuffer *commandBuffer, Uint32 numVertices, Uint32 numInstances,
                                 Uint32 firstVertex, Uint32 firstInstance)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    if (!renderer->pipeline) {
        return;
    }
    WEBGL_INTERNAL_BindUniforms(renderer);
    WEBGL_INTERNAL_BindAttributes(renderer, 0, firstInstance);
    glDrawArraysInstanced(renderer->pipeline->primitive, (GLint)firstVertex, (GLsizei)numVertices,
                          (GLsizei)numInstances);
}

static void WEBGL_DrawPrimitivesIndirect(SDL_GPUCommandBuffer *commandBuffer, SDL_GPUBuffer *buffer, Uint32 offset,
                                         Uint32 drawCount)
{
    (void)commandBuffer;
    (void)buffer;
    (void)offset;
    (void)drawCount;
    SDL_LogError(SDL_LOG_CATEGORY_GPU, "WebGL has no indirect draws");
}

static void WEBGL_DrawIndexedPrimitivesIndirect(SDL_GPUCommandBuffer *commandBuffer, SDL_GPUBuffer *buffer,
                                                Uint32 offset, Uint32 drawCount)
{
    WEBGL_DrawPrimitivesIndirect(commandBuffer, buffer, offset, drawCount);
}

// ---------------------------------------------------------------------------------------------------------------------
// Compute: WebGL2 has none.

static void WEBGL_BeginComputePass(SDL_GPUCommandBuffer *commandBuffer,
                                   const SDL_GPUStorageTextureReadWriteBinding *storageTextureBindings,
                                   Uint32 numStorageTextureBindings,
                                   const SDL_GPUStorageBufferReadWriteBinding *storageBufferBindings,
                                   Uint32 numStorageBufferBindings)
{
    (void)commandBuffer;
    (void)storageTextureBindings;
    (void)numStorageTextureBindings;
    (void)storageBufferBindings;
    (void)numStorageBufferBindings;
    SDL_LogError(SDL_LOG_CATEGORY_GPU, "WebGL has no compute shaders");
}

static void WEBGL_BindComputePipeline(SDL_GPUCommandBuffer *commandBuffer, SDL_GPUComputePipeline *computePipeline)
{
    (void)commandBuffer;
    (void)computePipeline;
}

static void WEBGL_BindComputeSamplers(SDL_GPUCommandBuffer *commandBuffer, Uint32 firstSlot,
                                      const SDL_GPUTextureSamplerBinding *textureSamplerBindings, Uint32 numBindings)
{
    (void)commandBuffer;
    (void)firstSlot;
    (void)textureSamplerBindings;
    (void)numBindings;
}

static void WEBGL_BindComputeStorageTextures(SDL_GPUCommandBuffer *commandBuffer, Uint32 firstSlot,
                                             SDL_GPUTexture *const *storageTextures, Uint32 numBindings)
{
    (void)commandBuffer;
    (void)firstSlot;
    (void)storageTextures;
    (void)numBindings;
}

static void WEBGL_BindComputeStorageBuffers(SDL_GPUCommandBuffer *commandBuffer, Uint32 firstSlot,
                                            SDL_GPUBuffer *const *storageBuffers, Uint32 numBindings)
{
    (void)commandBuffer;
    (void)firstSlot;
    (void)storageBuffers;
    (void)numBindings;
}

static void WEBGL_PushComputeUniformData(SDL_GPUCommandBuffer *commandBuffer, Uint32 slotIndex, const void *data,
                                         Uint32 length)
{
    (void)commandBuffer;
    (void)slotIndex;
    (void)data;
    (void)length;
}

static void WEBGL_DispatchCompute(SDL_GPUCommandBuffer *commandBuffer, Uint32 groupcountX, Uint32 groupcountY,
                                  Uint32 groupcountZ)
{
    (void)commandBuffer;
    (void)groupcountX;
    (void)groupcountY;
    (void)groupcountZ;
}

static void WEBGL_DispatchComputeIndirect(SDL_GPUCommandBuffer *commandBuffer, SDL_GPUBuffer *buffer, Uint32 offset)
{
    (void)commandBuffer;
    (void)buffer;
    (void)offset;
}

static void WEBGL_EndComputePass(SDL_GPUCommandBuffer *commandBuffer)
{
    (void)commandBuffer;
}

// ---------------------------------------------------------------------------------------------------------------------
// Copies

static void WEBGL_BeginCopyPass(SDL_GPUCommandBuffer *commandBuffer)
{
    (void)commandBuffer;
}

static void WEBGL_EndCopyPass(SDL_GPUCommandBuffer *commandBuffer)
{
    (void)commandBuffer;
}

static void WEBGL_UploadToTexture(SDL_GPUCommandBuffer *commandBuffer, const SDL_GPUTextureTransferInfo *source,
                                  const SDL_GPUTextureRegion *destination, bool cycle)
{
    (void)cycle;
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    const WebGLTransferBuffer *transfer = (const WebGLTransferBuffer *)source->transfer_buffer;
    const WebGLTexture *texture = (const WebGLTexture *)destination->texture;
    const Uint32 rowPixels = source->pixels_per_row ? source->pixels_per_row : destination->w;
    const Uint32 layerRows = source->rows_per_layer ? source->rows_per_layer : destination->h;
    const Uint8 *pixels = transfer->data + source->offset;

    // WebGL has no BGRA upload: swap a copy into RGBA.
    Uint8 *swapped = NULL;
    if (texture->format.swapRedBlue) {
        const size_t bytes = (size_t)rowPixels * layerRows * destination->d * 4;
        swapped = (Uint8 *)SDL_malloc(bytes);
        if (!swapped) {
            return;
        }
        SDL_memcpy(swapped, pixels, bytes);
        WEBGL_INTERNAL_SwapRedBlue(swapped, bytes / 4);
        pixels = swapped;
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, (GLint)rowPixels);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, (GLint)layerRows);
    WEBGL_INTERNAL_BindTextureToEdit(renderer, texture);
    if (texture->target == GL_TEXTURE_2D_ARRAY || texture->target == GL_TEXTURE_3D) {
        const GLint z = (GLint)(texture->target == GL_TEXTURE_3D ? destination->z : destination->layer);
        glTexSubImage3D(texture->target, (GLint)destination->mip_level, (GLint)destination->x, (GLint)destination->y,
                        z, (GLsizei)destination->w, (GLsizei)destination->h, (GLsizei)destination->d,
                        texture->format.format, texture->format.type, pixels);
    } else {
        const GLenum target = texture->target == GL_TEXTURE_CUBE_MAP ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + destination->layer
                                                                     : GL_TEXTURE_2D;
        glTexSubImage2D(target, (GLint)destination->mip_level, (GLint)destination->x, (GLint)destination->y,
                        (GLsizei)destination->w, (GLsizei)destination->h, texture->format.format,
                        texture->format.type, pixels);
    }
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, 0);
    SDL_free(swapped);
}

static void WEBGL_UploadToBuffer(SDL_GPUCommandBuffer *commandBuffer, const SDL_GPUTransferBufferLocation *source,
                                 const SDL_GPUBufferRegion *destination, bool cycle)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    const WebGLTransferBuffer *transfer = (const WebGLTransferBuffer *)source->transfer_buffer;
    const WebGLBuffer *buffer = (const WebGLBuffer *)destination->buffer;
    if (buffer->target == GL_ELEMENT_ARRAY_BUFFER) {
        glBindVertexArray(renderer->vertexArray);
    }
    WEBGL_INTERNAL_BindBuffer(renderer, buffer);
    if (cycle && destination->offset == 0 && destination->size == buffer->size) {
        // The whole buffer: let GL hand over fresh storage rather than wait for draws still reading the old.
        glBufferData(buffer->target, buffer->size, transfer->data + source->offset, GL_DYNAMIC_DRAW);
    } else {
        glBufferSubData(buffer->target, destination->offset, destination->size, transfer->data + source->offset);
    }
    if (buffer->target == GL_ELEMENT_ARRAY_BUFFER && renderer->indexBuffer) {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, renderer->indexBuffer->buffer);
    }
}

static void WEBGL_DownloadFromTexture(SDL_GPUCommandBuffer *commandBuffer, const SDL_GPUTextureRegion *source,
                                      const SDL_GPUTextureTransferInfo *destination)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    const WebGLTexture *texture = (const WebGLTexture *)source->texture;
    WebGLTransferBuffer *transfer = (WebGLTransferBuffer *)destination->transfer_buffer;
    const Uint32 rowPixels = destination->pixels_per_row ? destination->pixels_per_row : source->w;
    Uint8 *pixels = transfer->data + destination->offset;

    glBindFramebuffer(GL_READ_FRAMEBUFFER,
                      WEBGL_INTERNAL_TextureFramebuffer(renderer, texture, source->mip_level, source->layer));
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ROW_LENGTH, (GLint)rowPixels);
    glReadPixels((GLint)source->x, (GLint)source->y, (GLsizei)source->w, (GLsizei)source->h, texture->format.format,
                 texture->format.type, pixels);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    if (texture->format.swapRedBlue) {
        for (Uint32 row = 0; row < source->h; row += 1) {
            WEBGL_INTERNAL_SwapRedBlue(pixels + (size_t)row * rowPixels * 4, source->w);
        }
    }
}

static void WEBGL_DownloadFromBuffer(SDL_GPUCommandBuffer *commandBuffer, const SDL_GPUBufferRegion *source,
                                     const SDL_GPUTransferBufferLocation *destination)
{
    (void)commandBuffer;
    const WebGLBuffer *buffer = (const WebGLBuffer *)source->buffer;
    WebGLTransferBuffer *transfer = (WebGLTransferBuffer *)destination->transfer_buffer;
    glBindBuffer(GL_COPY_READ_BUFFER, buffer->buffer);
    // Emscripten's glGetBufferSubData is WebGL2's getBufferSubData.
    glGetBufferSubData(GL_COPY_READ_BUFFER, source->offset, source->size, transfer->data + destination->offset);
}

static void WEBGL_CopyTextureToTexture(SDL_GPUCommandBuffer *commandBuffer, const SDL_GPUTextureLocation *source,
                                       const SDL_GPUTextureLocation *destination, Uint32 w, Uint32 h, Uint32 d,
                                       bool cycle)
{
    (void)cycle;
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    const WebGLTexture *from = (const WebGLTexture *)source->texture;
    const WebGLTexture *to = (const WebGLTexture *)destination->texture;
    const GLbitfield mask = from->format.depth ? (GL_DEPTH_BUFFER_BIT | (from->format.stencil ? GL_STENCIL_BUFFER_BIT : 0))
                                               : GL_COLOR_BUFFER_BIT;
    glDisable(GL_SCISSOR_TEST);
    for (Uint32 z = 0; z < d; z += 1) {
        WEBGL_INTERNAL_BindCopyFramebuffers(renderer, from, source->mip_level, source->layer + z, to,
                                            destination->mip_level, destination->layer + z);
        glBlitFramebuffer((GLint)source->x, (GLint)source->y, (GLint)(source->x + w), (GLint)(source->y + h),
                          (GLint)destination->x, (GLint)destination->y, (GLint)(destination->x + w),
                          (GLint)(destination->y + h), mask, GL_NEAREST);
    }
}

static void WEBGL_CopyBufferToBuffer(SDL_GPUCommandBuffer *commandBuffer, const SDL_GPUBufferLocation *source,
                                     const SDL_GPUBufferLocation *destination, Uint32 size, bool cycle)
{
    (void)commandBuffer;
    (void)cycle;
    glBindBuffer(GL_COPY_READ_BUFFER, ((const WebGLBuffer *)source->buffer)->buffer);
    glBindBuffer(GL_COPY_WRITE_BUFFER, ((const WebGLBuffer *)destination->buffer)->buffer);
    glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, source->offset, destination->offset, size);
}

static void WEBGL_GenerateMipmaps(SDL_GPUCommandBuffer *commandBuffer, SDL_GPUTexture *texture)
{
    (void)commandBuffer;
    const WebGLTexture *glTexture = (const WebGLTexture *)texture;
    WEBGL_INTERNAL_BindTextureToEdit(((WebGLCommandBuffer *)commandBuffer)->renderer, glTexture);
    glGenerateMipmap(glTexture->target);
}

static void WEBGL_Blit(SDL_GPUCommandBuffer *commandBuffer, const SDL_GPUBlitInfo *info)
{
    WebGLRenderer *renderer = ((WebGLCommandBuffer *)commandBuffer)->renderer;
    const WebGLTexture *source = (const WebGLTexture *)info->source.texture;
    const WebGLTexture *destination = (const WebGLTexture *)info->destination.texture;
    WEBGL_INTERNAL_BindCopyFramebuffers(renderer, source, info->source.mip_level, info->source.layer_or_depth_plane,
                                        destination, info->destination.mip_level,
                                        info->destination.layer_or_depth_plane);
    WEBGL_INTERNAL_OpenWriteMasks();
    if (info->load_op == SDL_GPU_LOADOP_CLEAR) {
        WEBGL_INTERNAL_ClearColor(0, destination, info->clear_color);
    }

    GLint sx0 = (GLint)info->source.x;
    GLint sy0 = (GLint)info->source.y;
    GLint sx1 = (GLint)(info->source.x + info->source.w);
    GLint sy1 = (GLint)(info->source.y + info->source.h);
    if (info->flip_mode & SDL_FLIP_HORIZONTAL) {
        const GLint swap = sx0;
        sx0 = sx1;
        sx1 = swap;
    }
    if (info->flip_mode & SDL_FLIP_VERTICAL) {
        const GLint swap = sy0;
        sy0 = sy1;
        sy1 = swap;
    }
    glBlitFramebuffer(sx0, sy0, sx1, sy1, (GLint)info->destination.x, (GLint)info->destination.y,
                      (GLint)(info->destination.x + info->destination.w),
                      (GLint)(info->destination.y + info->destination.h), GL_COLOR_BUFFER_BIT,
                      info->filter == SDL_GPU_FILTER_LINEAR ? GL_LINEAR : GL_NEAREST);
}

// ---------------------------------------------------------------------------------------------------------------------
// Swapchain

static void WEBGL_INTERNAL_CanvasSize(WebGLRenderer *renderer, int *width, int *height)
{
    if (emscripten_get_canvas_element_size(renderer->canvasSelector, width, height) != EMSCRIPTEN_RESULT_SUCCESS ||
        *width <= 0 || *height <= 0) {
        *width = 1;
        *height = 1;
    }
}

static bool WEBGL_SupportsSwapchainComposition(SDL_GPURenderer *driverData, SDL_Window *window,
                                               SDL_GPUSwapchainComposition swapchainComposition)
{
    (void)driverData;
    (void)window;
    return swapchainComposition == SDL_GPU_SWAPCHAINCOMPOSITION_SDR ||
           swapchainComposition == SDL_GPU_SWAPCHAINCOMPOSITION_SDR_LINEAR;
}

static bool WEBGL_SupportsPresentMode(SDL_GPURenderer *driverData, SDL_Window *window, SDL_GPUPresentMode presentMode)
{
    (void)driverData;
    (void)window;
    return presentMode == SDL_GPU_PRESENTMODE_VSYNC;
}

static SDL_GPUTextureFormat WEBGL_INTERNAL_SwapchainFormat(const WebGLRenderer *renderer)
{
    return renderer->composition == SDL_GPU_SWAPCHAINCOMPOSITION_SDR_LINEAR ? SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB
                                                                             : SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
}

static void WEBGL_INTERNAL_DestroySwapchain(WebGLRenderer *renderer)
{
    if (renderer->swapchain) {
        WebGLTexture *swapchain = renderer->swapchain;
        renderer->swapchain = NULL;
        WEBGL_INTERNAL_DestroyTexture(renderer, swapchain);
    }
}

// The offscreen texture standing in for the canvas, at the canvas's size.
static WebGLTexture *WEBGL_INTERNAL_FetchSwapchain(WebGLRenderer *renderer)
{
    int width, height;
    WEBGL_INTERNAL_CanvasSize(renderer, &width, &height);
    WebGLTexture *swapchain = renderer->swapchain;
    if (swapchain && swapchain->header.info.width == (Uint32)width && swapchain->header.info.height == (Uint32)height &&
        swapchain->header.info.format == WEBGL_INTERNAL_SwapchainFormat(renderer)) {
        return swapchain;
    }
    WEBGL_INTERNAL_DestroySwapchain(renderer);

    SDL_GPUTextureCreateInfo info;
    SDL_zero(info);
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = WEBGL_INTERNAL_SwapchainFormat(renderer);
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = (Uint32)width;
    info.height = (Uint32)height;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    renderer->swapchain = (WebGLTexture *)WEBGL_CreateTexture((SDL_GPURenderer *)renderer, &info);
    return renderer->swapchain;
}

static bool WEBGL_ClaimWindow(SDL_GPURenderer *driverData, SDL_Window *window)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    if (renderer->window) {
        SDL_SetError("WebGL: the canvas is already claimed");
        return false;
    }
    renderer->window = window;
    renderer->composition = SDL_GPU_SWAPCHAINCOMPOSITION_SDR;
    return true;
}

static void WEBGL_ReleaseWindow(SDL_GPURenderer *driverData, SDL_Window *window)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    if (renderer->window == window) {
        renderer->window = NULL;
        WEBGL_INTERNAL_DestroySwapchain(renderer);
    }
}

static bool WEBGL_SetSwapchainParameters(SDL_GPURenderer *driverData, SDL_Window *window,
                                         SDL_GPUSwapchainComposition swapchainComposition,
                                         SDL_GPUPresentMode presentMode)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    if (!WEBGL_SupportsSwapchainComposition(driverData, window, swapchainComposition) ||
        !WEBGL_SupportsPresentMode(driverData, window, presentMode)) {
        SDL_SetError("WebGL: unsupported swapchain composition or present mode");
        return false;
    }
    renderer->composition = swapchainComposition;
    return true;
}

static bool WEBGL_SetAllowedFramesInFlight(SDL_GPURenderer *driverData, Uint32 allowedFramesInFlight)
{
    (void)driverData;
    (void)allowedFramesInFlight;
    return true;
}

static SDL_GPUTextureFormat WEBGL_GetSwapchainTextureFormat(SDL_GPURenderer *driverData, SDL_Window *window)
{
    (void)window;
    return WEBGL_INTERNAL_SwapchainFormat((WebGLRenderer *)driverData);
}

static bool WEBGL_AcquireSwapchainTexture(SDL_GPUCommandBuffer *commandBuffer, SDL_Window *window,
                                          SDL_GPUTexture **swapchainTexture, Uint32 *swapchainTextureWidth,
                                          Uint32 *swapchainTextureHeight)
{
    WebGLCommandBuffer *glCommandBuffer = (WebGLCommandBuffer *)commandBuffer;
    WebGLRenderer *renderer = glCommandBuffer->renderer;
    if (renderer->window != window) {
        SDL_SetError("WebGL: window not claimed");
        return false;
    }
    WebGLTexture *swapchain = WEBGL_INTERNAL_FetchSwapchain(renderer);
    if (!swapchain) {
        return false;
    }
    *swapchainTexture = (SDL_GPUTexture *)swapchain;
    if (swapchainTextureWidth) {
        *swapchainTextureWidth = swapchain->header.info.width;
    }
    if (swapchainTextureHeight) {
        *swapchainTextureHeight = swapchain->header.info.height;
    }
    glCommandBuffer->presentPending = true;
    return true;
}

static bool WEBGL_WaitForSwapchain(SDL_GPURenderer *driverData, SDL_Window *window)
{
    (void)driverData;
    (void)window;
    return true;
}

static bool WEBGL_WaitAndAcquireSwapchainTexture(SDL_GPUCommandBuffer *commandBuffer, SDL_Window *window,
                                                 SDL_GPUTexture **swapchainTexture, Uint32 *swapchainTextureWidth,
                                                 Uint32 *swapchainTextureHeight)
{
    return WEBGL_AcquireSwapchainTexture(commandBuffer, window, swapchainTexture, swapchainTextureWidth,
                                         swapchainTextureHeight);
}

// The swapchain texture into the canvas, flipped: its first row is the top, the canvas's is the bottom. The browser
// shows the canvas when control returns to it.
static void WEBGL_INTERNAL_Present(WebGLRenderer *renderer)
{
    const WebGLTexture *swapchain = renderer->swapchain;
    if (!swapchain) {
        return;
    }
    const GLint width = (GLint)swapchain->header.info.width;
    const GLint height = (GLint)swapchain->header.info.height;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, WEBGL_INTERNAL_TextureFramebuffer(renderer, swapchain, 0, 0));
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    glBlitFramebuffer(0, 0, width, height, 0, height, width, 0, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// ---------------------------------------------------------------------------------------------------------------------
// Submission and fences

static bool WEBGL_Submit(SDL_GPUCommandBuffer *commandBuffer)
{
    WebGLCommandBuffer *glCommandBuffer = (WebGLCommandBuffer *)commandBuffer;
    WebGLRenderer *renderer = glCommandBuffer->renderer;
    if (glCommandBuffer->presentPending) {
        WEBGL_INTERNAL_Present(renderer);
    }
    WEBGL_INTERNAL_RecycleCommandBuffer(renderer, glCommandBuffer);
    return true;
}

static SDL_GPUFence *WEBGL_SubmitAndAcquireFence(SDL_GPUCommandBuffer *commandBuffer)
{
    WEBGL_Submit(commandBuffer);
    WebGLFence *fence = (WebGLFence *)SDL_calloc(1, sizeof(WebGLFence));
    if (fence) {
        fence->signaled = true;
    }
    return (SDL_GPUFence *)fence;
}

static bool WEBGL_Cancel(SDL_GPUCommandBuffer *commandBuffer)
{
    WebGLCommandBuffer *glCommandBuffer = (WebGLCommandBuffer *)commandBuffer;
    WEBGL_INTERNAL_RecycleCommandBuffer(glCommandBuffer->renderer, glCommandBuffer);
    return true;
}

static bool WEBGL_Wait(SDL_GPURenderer *driverData)
{
    (void)driverData;
    return true;
}

static bool WEBGL_WaitForFences(SDL_GPURenderer *driverData, bool waitAll, SDL_GPUFence *const *fences,
                                Uint32 numFences)
{
    (void)driverData;
    (void)waitAll;
    (void)fences;
    (void)numFences;
    return true;
}

static bool WEBGL_QueryFence(SDL_GPURenderer *driverData, SDL_GPUFence *fence)
{
    (void)driverData;
    return ((WebGLFence *)fence)->signaled;
}

static void WEBGL_ReleaseFence(SDL_GPURenderer *driverData, SDL_GPUFence *fence)
{
    (void)driverData;
    SDL_free(fence);
}

// ---------------------------------------------------------------------------------------------------------------------
// Device

static bool WEBGL_SupportsTextureFormat(SDL_GPURenderer *driverData, SDL_GPUTextureFormat format,
                                        SDL_GPUTextureType type, SDL_GPUTextureUsageFlags usage)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    (void)type;
    const WebGLFormat glFormat = WEBGL_INTERNAL_Format(format);
    if (glFormat.internalFormat == 0) {
        return false;
    }
    if (usage & (SDL_GPU_TEXTUREUSAGE_GRAPHICS_STORAGE_READ | SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_READ |
                 SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_WRITE |
                 SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_SIMULTANEOUS_READ_WRITE)) {
        return false;
    }
    if ((usage & SDL_GPU_TEXTUREUSAGE_COLOR_TARGET) && !WEBGL_INTERNAL_IsColorRenderable(renderer, &glFormat)) {
        return false;
    }
    if ((usage & SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET) && !glFormat.depth) {
        return false;
    }
    return true;
}

static bool WEBGL_SupportsSampleCount(SDL_GPURenderer *driverData, SDL_GPUTextureFormat format,
                                      SDL_GPUSampleCount desiredSampleCount)
{
    WebGLRenderer *renderer = (WebGLRenderer *)driverData;
    if (desiredSampleCount == SDL_GPU_SAMPLECOUNT_1) {
        return true;
    }
    const WebGLFormat glFormat = WEBGL_INTERNAL_Format(format);
    return glFormat.internalFormat != 0 && (1 << desiredSampleCount) <= WEBGL_INTERNAL_MaxSamples(renderer, &glFormat);
}

static SDL_PropertiesID WEBGL_GetDeviceProperties(SDL_GPUDevice *device)
{
    (void)device;
    return 0;
}

static void WEBGL_DestroyDevice(SDL_GPUDevice *device)
{
    WebGLRenderer *renderer = (WebGLRenderer *)device->driverData;
    WEBGL_INTERNAL_DestroySwapchain(renderer);
    for (Uint32 i = 0; i < renderer->numFramebuffers; i += 1) {
        glDeleteFramebuffers(1, &renderer->framebuffers[i].framebuffer);
    }
    for (Uint32 i = 0; i < renderer->numPrograms; i += 1) {
        glDeleteProgram(renderer->programs[i]->program);
        SDL_free(renderer->programs[i]);
    }
    SDL_free(renderer->programs);
    for (Uint32 i = 0; i < renderer->numFreeCommandBuffers; i += 1) {
        SDL_free(renderer->freeCommandBuffers[i]);
    }
    SDL_free(renderer->freeCommandBuffers);
    for (Uint32 slot = 0; slot < WEBGL_MAX_UNIFORM_SLOTS; slot += 1) {
        SDL_free(renderer->vertexUniforms[slot].data);
        SDL_free(renderer->fragmentUniforms[slot].data);
    }
    glDeleteBuffers(WEBGL_UNIFORM_BINDING_POINTS, renderer->uniformBuffers);
    SDL_free(renderer->uniformScratch);
    glDeleteVertexArrays(1, &renderer->vertexArray);
    emscripten_webgl_make_context_current(0);
    emscripten_webgl_destroy_context(renderer->context);
    SDL_free(renderer);
    SDL_free(device);
}

// The canvas SDL's Emscripten video driver renders into.
static void WEBGL_INTERNAL_CanvasSelector(char *selector, size_t size)
{
    const char *hint = SDL_GetHint(SDL_HINT_EMSCRIPTEN_CANVAS_SELECTOR);
    SDL_strlcpy(selector, hint && *hint ? hint : "#canvas", size);
}

static EMSCRIPTEN_WEBGL_CONTEXT_HANDLE WEBGL_INTERNAL_CreateContext(const char *canvasSelector, bool preferLowPower)
{
    EmscriptenWebGLContextAttributes attributes;
    emscripten_webgl_init_context_attributes(&attributes);
    attributes.majorVersion = 2;
    attributes.minorVersion = 0;
    // Everything renders offscreen and is flipped into the canvas, which needs no depth, stencil or multisampling.
    attributes.alpha = false;
    attributes.depth = false;
    attributes.stencil = false;
    attributes.antialias = false;
    attributes.premultipliedAlpha = false;
    attributes.preserveDrawingBuffer = false;
    attributes.powerPreference = preferLowPower ? EM_WEBGL_POWER_PREFERENCE_LOW_POWER
                                                : EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
    attributes.enableExtensionsByDefault = false;
    return emscripten_webgl_create_context(canvasSelector, &attributes);
}

static void WEBGL_INTERNAL_QueryCapabilities(WebGLRenderer *renderer)
{
    renderer->colorBufferFloat = emscripten_webgl_enable_extension(renderer->context, "EXT_color_buffer_float");
    renderer->textureFloatLinear = emscripten_webgl_enable_extension(renderer->context, "OES_texture_float_linear");
    renderer->anisotropy = emscripten_webgl_enable_extension(renderer->context, "EXT_texture_filter_anisotropic");
    renderer->maxAnisotropy = 1.0f;
    if (renderer->anisotropy) {
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &renderer->maxAnisotropy);
    }
    glGetIntegerv(GL_MAX_SAMPLES, &renderer->maxSamples);
}

static bool WEBGL_PrepareDriver(SDL_VideoDevice *_this, SDL_PropertiesID props)
{
    (void)_this;
    if (!SDL_GetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_GLSL_ES_BOOLEAN, false)) {
        return false;
    }
    return EM_ASM_INT({ return typeof WebGL2RenderingContext !== 'undefined' ? 1 : 0; }) != 0;
}

static SDL_GPUDevice *WEBGL_CreateDevice(bool debugMode, bool preferLowPower, SDL_PropertiesID props)
{
    (void)props;
    WebGLRenderer *renderer = (WebGLRenderer *)SDL_calloc(1, sizeof(WebGLRenderer));
    if (!renderer) {
        return NULL;
    }
    WEBGL_INTERNAL_CanvasSelector(renderer->canvasSelector, sizeof(renderer->canvasSelector));
    renderer->context = WEBGL_INTERNAL_CreateContext(renderer->canvasSelector, preferLowPower);
    if (renderer->context <= 0 || emscripten_webgl_make_context_current(renderer->context) != EMSCRIPTEN_RESULT_SUCCESS) {
        SDL_SetError("WebGL: no WebGL2 context on %s", renderer->canvasSelector);
        SDL_free(renderer);
        return NULL;
    }
    WEBGL_INTERNAL_QueryCapabilities(renderer);

    glGenVertexArrays(1, &renderer->vertexArray);
    glBindVertexArray(renderer->vertexArray);
    // Each binding point keeps its buffer; a 16-byte placeholder until a slot fills it.
    glGenBuffers(WEBGL_UNIFORM_BINDING_POINTS, renderer->uniformBuffers);
    for (Uint32 point = 0; point < WEBGL_UNIFORM_BINDING_POINTS; point += 1) {
        glBindBuffer(GL_UNIFORM_BUFFER, renderer->uniformBuffers[point]);
        glBufferData(GL_UNIFORM_BUFFER, 16, NULL, GL_DYNAMIC_DRAW);
        glBindBufferBase(GL_UNIFORM_BUFFER, point, renderer->uniformBuffers[point]);
    }

    SDL_GPUDevice *result = (SDL_GPUDevice *)SDL_calloc(1, sizeof(SDL_GPUDevice));
    if (!result) {
        emscripten_webgl_destroy_context(renderer->context);
        SDL_free(renderer);
        return NULL;
    }
    ASSIGN_DRIVER(WEBGL)
    result->driverData = (SDL_GPURenderer *)renderer;
    result->shader_formats = SDL_GPU_SHADERFORMAT_GLSL_ES;
    result->debug_mode = debugMode;
    renderer->sdlDevice = result;

    SDL_LogInfo(SDL_LOG_CATEGORY_GPU, "WebGL2 device on %s: float targets %s, anisotropy %s, max samples %d",
                renderer->canvasSelector, renderer->colorBufferFloat ? "yes" : "no",
                renderer->anisotropy ? "yes" : "no", renderer->maxSamples);
    return result;
}

SDL_GPUBootstrap WebGL2Driver = {
    "webgl",
    WEBGL_PrepareDriver,
    WEBGL_CreateDevice
};
