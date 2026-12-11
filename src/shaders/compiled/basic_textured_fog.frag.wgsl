diagnostic(off, derivative_uniformity);

struct FSInput {
    pos: vec4<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
    fogFactor: f32,
    eyeDepth: f32,
}

struct SceneLighting {
    sceneLightDirection: vec4<f32>,
    sceneLightColor: vec4<f32>,
    diffuseCurve: vec4<f32>,
    rimParameters: vec4<f32>,
    specularParameters: vec4<f32>,
    sceneFogColor: vec4<f32>,
    sceneFogParameters: vec4<f32>,
    cameraPosition: vec4<f32>,
    sunViewProjection: mat4x4<f32>,
    sunShadowParameters: vec4<f32>,
    lightingParameters: vec4<f32>,
    cloudParameters: vec4<f32>,
    cloudOffset: vec4<f32>,
    skyFill: vec4<f32>,
    sunTowards: vec4<f32>,
    sunColor: vec4<f32>,
}

struct FogUniforms {
    fogEnabled: u32,
    alphaDiscardEnabled: u32,
    alphaThreshold: f32,
    alphaToCoverage: u32,
    fogStart: f32,
    fogEnd: f32,
    fogPadding: vec2<f32>,
    fogColor: vec4<f32>,
}

@group(3) @binding(1) 
var<uniform> unnamed: SceneLighting;
@group(2) @binding(0) 
var tex: texture_2d<f32>;
@group(2) @binding(1) 
var s: sampler;
@group(3) @binding(0) 
var<uniform> unnamed_1: FogUniforms;
var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> input_u002e_color_1: vec4<f32>;
var<private> input_u002e_fogFactor_1: f32;
var<private> input_u002e_eyeDepth_1: f32;
var<private> u0040_entryPointOutput: vec4<f32>;

fn EnhancedFogAmount_u0028_f1_u003b(eyeDepth: ptr<function, f32>) -> f32 {
    var scaledDistance: f32;

    let _e27 = (*eyeDepth);
    let _e30 = unnamed.sceneFogParameters[0u];
    let _e35 = unnamed.sceneFogParameters[2u];
    scaledDistance = (max((_e27 - _e30), 0f) * _e35);
    let _e37 = scaledDistance;
    let _e39 = scaledDistance;
    return clamp((1f - exp((-(_e37) * _e39))), 0f, 1f);
}

fn DrawFogColor_u0028_() -> vec3<f32> {
    let _e26 = unnamed.sceneFogColor;
    return _e26.xyz;
}

fn DrawColor_u0028_vf3_u003b(color: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e26 = (*color);
    return _e26;
}

fn PaintedColor_u0028_vf3_u003b(color_1: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e26 = (*color_1);
    return _e26;
}

fn TexelColor_u0028_vf3_u003b(texel: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e26 = (*texel);
    return _e26;
}

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf2_u002d_vf4_u002d_f1_u002d_f11_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var texel_1: vec4<f32>;
    var color_2: vec4<f32>;
    var param: vec3<f32>;
    var param_1: vec3<f32>;
    var param_2: vec3<f32>;
    var edge: f32;
    var param_3: f32;

    let _e34 = (*input).uv;
    let _e35 = textureSample(tex, s, _e34);
    texel_1 = _e35;
    let _e36 = texel_1;
    param = _e36.xyz;
    let _e38 = TexelColor_u0028_vf3_u003b((&param));
    let _e40 = (*input).color;
    param_1 = _e40.xyz;
    let _e42 = PaintedColor_u0028_vf3_u003b((&param_1));
    param_2 = (_e38 * _e42);
    let _e44 = DrawColor_u0028_vf3_u003b((&param_2));
    let _e46 = texel_1[3u];
    let _e49 = (*input).color[3u];
    color_2 = vec4<f32>(_e44.x, _e44.y, _e44.z, (_e46 * _e49));
    let _e56 = unnamed_1.alphaToCoverage;
    if (_e56 != 0u) {
        let _e59 = color_2[3u];
        let _e61 = unnamed_1.alphaThreshold;
        let _e64 = color_2[3u];
        let _e65 = fwidth(_e64);
        edge = clamp((((_e59 - _e61) / max(_e65, 0.0001f)) + 0.5f), 0f, 1f);
        let _e70 = edge;
        let _e72 = color_2[3u];
        color_2[3u] = (_e72 * _e70);
        let _e76 = color_2[3u];
        if (_e76 <= 0f) {
            discard;
        }
    } else {
        let _e79 = unnamed_1.alphaDiscardEnabled;
        let _e82 = color_2[3u];
        let _e84 = unnamed_1.alphaThreshold;
        if ((_e79 != 0u) && (_e82 <= _e84)) {
            discard;
        }
    }
    let _e88 = unnamed_1.fogEnabled;
    let _e92 = unnamed.sceneFogColor[3u];
    if ((_e88 != 0u) && (_e92 > 0f)) {
        let _e95 = color_2;
        let _e97 = DrawFogColor_u0028_();
        let _e99 = (*input).eyeDepth;
        param_3 = _e99;
        let _e100 = EnhancedFogAmount_u0028_f1_u003b((&param_3));
        let _e102 = mix(_e95.xyz, _e97, vec3(_e100));
        color_2[0u] = _e102.x;
        color_2[1u] = _e102.y;
        color_2[2u] = _e102.z;
    }
    let _e109 = color_2;
    return _e109;
}

fn main_1() {
    var input_1: FSInput;
    var param_4: FSInput;

    let _e27 = input_u002e_pos_1;
    input_1.pos = _e27;
    let _e29 = input_u002e_uv_1;
    input_1.uv = _e29;
    let _e31 = input_u002e_color_1;
    input_1.color = _e31;
    let _e33 = input_u002e_fogFactor_1;
    input_1.fogFactor = _e33;
    let _e35 = input_u002e_eyeDepth_1;
    input_1.eyeDepth = _e35;
    let _e37 = input_1;
    param_4 = _e37;
    let _e38 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf2_u002d_vf4_u002d_f1_u002d_f11_u003b((&param_4));
    u0040_entryPointOutput = _e38;
    return;
}

@fragment 
fn main(@builtin(position) input_u002e_pos: vec4<f32>, @location(0) input_u002e_uv: vec2<f32>, @location(1) input_u002e_color: vec4<f32>, @location(2) input_u002e_fogFactor: f32, @location(3) input_u002e_eyeDepth: f32) -> @location(0) vec4<f32> {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_uv_1 = input_u002e_uv;
    input_u002e_color_1 = input_u002e_color;
    input_u002e_fogFactor_1 = input_u002e_fogFactor;
    input_u002e_eyeDepth_1 = input_u002e_eyeDepth;
    main_1();
    let _e11 = u0040_entryPointOutput;
    return _e11;
}
