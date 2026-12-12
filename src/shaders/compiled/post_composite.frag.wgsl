diagnostic(off, derivative_uniformity);

struct FSInput {
    pos: vec4<f32>,
    uv: vec2<f32>,
}

struct CompositeUniforms {
    inverseTargetSize: vec2<f32>,
    bloomScale: f32,
    gradingStrength: f32,
    toneMapKnee: f32,
    ditherAmount: f32,
    ambientOcclusionStrength: f32,
    ambientOcclusionEffects: f32,
    toneMapParameters: vec4<f32>,
    styleParameters: vec4<f32>,
}

@group(3) @binding(0) 
var<uniform> unnamed: CompositeUniforms;
@group(2) @binding(0) 
var scene: texture_2d<f32>;
@group(2) @binding(1) 
var sceneSampler: sampler;
@group(2) @binding(2) 
var bloom: texture_2d<f32>;
@group(2) @binding(3) 
var bloomSampler: sampler;
var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> u0040_entryPointOutput: vec4<f32>;
@group(2) @binding(6) 
var ambientOcclusion: texture_2d<f32>;
@group(2) @binding(7) 
var ambientOcclusionSampler: sampler;
@group(2) @binding(8) 
var bloomSource: texture_2d<f32>;
@group(2) @binding(9) 
var bloomSourceSampler: sampler;
@group(2) @binding(4) 
var grading: texture_2d<f32>;
@group(2) @binding(5) 
var gradingSampler: sampler;

fn DitherNoise_u0028_vf2_u003b(pixel: ptr<function, vec2<f32>>) -> f32 {
    let _e44 = (*pixel);
    return fract((52.982918f * fract(dot(_e44, vec2<f32>(0.06711056f, 0.00583715f)))));
}

fn PlayerStyle_u0028_vf3_u003b(display: ptr<function, vec3<f32>>) -> vec3<f32> {
    var balance: vec3<f32>;

    let _e47 = unnamed.styleParameters[1u];
    let _e51 = unnamed.styleParameters[1u];
    balance = vec3<f32>((1f + _e47), 1f, (1f - _e51));
    let _e54 = balance;
    let _e55 = balance;
    let _e59 = (*display);
    (*display) = (_e59 * (_e54 / vec3(dot(_e55, vec3<f32>(0.2126f, 0.7152f, 0.0722f)))));
    let _e61 = (*display);
    let _e66 = unnamed.styleParameters[2u];
    (*display) = clamp((((_e61 - vec3(0.5f)) * _e66) + vec3(0.5f)), vec3(0f), vec3(1f));
    let _e73 = (*display);
    let _e76 = unnamed.styleParameters[0u];
    return pow(_e73, vec3(_e76));
}

fn Grade_u0028_vf3_u003b(color: ptr<function, vec3<f32>>) -> vec3<f32> {
    var blue: f32;
    var lowerSlice: f32;
    var upperSlice: f32;
    var sliceBlend: f32;
    var x: f32;
    var y: f32;
    var lower: vec3<f32>;
    var upper: vec3<f32>;

    let _e53 = (*color)[2u];
    blue = (_e53 * 31f);
    let _e55 = blue;
    lowerSlice = floor(_e55);
    let _e57 = lowerSlice;
    upperSlice = min((_e57 + 1f), 31f);
    let _e60 = blue;
    let _e61 = lowerSlice;
    sliceBlend = (_e60 - _e61);
    let _e64 = (*color)[0u];
    x = (((_e64 * 31f) + 0.5f) / 1024f);
    let _e69 = (*color)[1u];
    y = (((_e69 * 31f) + 0.5f) / 32f);
    let _e73 = x;
    let _e74 = lowerSlice;
    let _e77 = y;
    let _e79 = textureSampleLevel(grading, gradingSampler, vec2<f32>((_e73 + (_e74 * 0.03125f)), _e77), 0f);
    lower = _e79.xyz;
    let _e81 = x;
    let _e82 = upperSlice;
    let _e85 = y;
    let _e87 = textureSampleLevel(grading, gradingSampler, vec2<f32>((_e81 + (_e82 * 0.03125f)), _e85), 0f);
    upper = _e87.xyz;
    let _e89 = lower;
    let _e90 = upper;
    let _e91 = sliceBlend;
    return mix(_e89, _e90, vec3(_e91));
}

fn ToneMapChannel_u0028_f1_u003b(value: ptr<function, f32>) -> f32 {
    var range: f32;

    let _e46 = unnamed.toneMapKnee;
    range = (1f - _e46);
    let _e48 = (*value);
    let _e50 = unnamed.toneMapKnee;
    let _e53 = unnamed.toneMapKnee;
    let _e54 = range;
    let _e55 = (*value);
    let _e57 = unnamed.toneMapKnee;
    let _e60 = range;
    let _e66 = (*value);
    return select(_e66, (_e53 + (_e54 * (1f - exp((-((_e55 - _e57)) / _e60))))), (_e48 > _e50));
}

fn SceneToDisplay_u0028_vf3_u003b_vf3_u003b(color_1: ptr<function, vec3<f32>>, glow: ptr<function, vec3<f32>>) -> vec3<f32> {
    var param: f32;
    var param_1: f32;
    var param_2: f32;

    let _e49 = unnamed.toneMapKnee;
    if (_e49 < 1f) {
        let _e51 = (*color_1);
        (*color_1) = max(_e51, vec3<f32>(0f, 0f, 0f));
        let _e54 = (*color_1)[0u];
        param = _e54;
        let _e55 = ToneMapChannel_u0028_f1_u003b((&param));
        let _e57 = (*color_1)[1u];
        param_1 = _e57;
        let _e58 = ToneMapChannel_u0028_f1_u003b((&param_1));
        let _e60 = (*color_1)[2u];
        param_2 = _e60;
        let _e61 = ToneMapChannel_u0028_f1_u003b((&param_2));
        (*color_1) = vec3<f32>(_e55, _e58, _e61);
    }
    let _e63 = (*glow);
    if any((_e63 > vec3<f32>(0f, 0f, 0f))) {
        let _e66 = (*color_1);
        let _e69 = (*glow);
        (*color_1) = (vec3(1f) - ((vec3(1f) - _e66) * (vec3(1f) - clamp(_e69, vec3(0f), vec3(1f)))));
    }
    let _e78 = (*color_1);
    return _e78;
}

fn SceneToGradedDisplay_u0028_vf3_u003b_vf3_u003b(color_2: ptr<function, vec3<f32>>, glow_1: ptr<function, vec3<f32>>) -> vec3<f32> {
    var display_1: vec3<f32>;
    var param_3: vec3<f32>;
    var param_4: vec3<f32>;
    var param_5: vec3<f32>;

    let _e49 = (*color_2);
    param_3 = _e49;
    let _e50 = (*glow_1);
    param_4 = _e50;
    let _e51 = SceneToDisplay_u0028_vf3_u003b_vf3_u003b((&param_3), (&param_4));
    display_1 = _e51;
    let _e53 = unnamed.gradingStrength;
    if (_e53 > 0f) {
        let _e55 = display_1;
        let _e56 = display_1;
        param_5 = _e56;
        let _e57 = Grade_u0028_vf3_u003b((&param_5));
        let _e59 = unnamed.gradingStrength;
        display_1 = mix(_e55, _e57, vec3(_e59));
    }
    let _e62 = display_1;
    return _e62;
}

fn AmbientOcclusion_u0028_vf2_u003b(uv: ptr<function, vec2<f32>>) -> f32 {
    var visibility: f32;
    var effect: vec3<f32>;
    var effectLight: f32;

    let _e47 = (*uv);
    let _e48 = textureSampleLevel(ambientOcclusion, ambientOcclusionSampler, _e47, 0f);
    visibility = _e48.x;
    let _e51 = unnamed.ambientOcclusionEffects;
    if (_e51 > 0f) {
        let _e53 = (*uv);
        let _e54 = textureSampleLevel(bloomSource, bloomSourceSampler, _e53, 0f);
        effect = _e54.xyz;
        let _e56 = effect;
        effectLight = dot(_e56, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
        let _e58 = visibility;
        let _e59 = effectLight;
        visibility = mix(_e58, 1f, clamp((_e59 * 4f), 0f, 1f));
    }
    let _e63 = visibility;
    let _e66 = unnamed.ambientOcclusionStrength;
    return max((1f - ((1f - _e63) * _e66)), 0f);
}

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var uv_1: vec2<f32>;
    var color_3: vec4<f32>;
    var param_6: vec2<f32>;
    var glow_2: vec3<f32>;
    var param_7: vec3<f32>;
    var param_8: vec3<f32>;
    var param_9: vec3<f32>;
    var param_10: vec2<f32>;

    let _e53 = (*input).pos;
    let _e56 = unnamed.inverseTargetSize;
    uv_1 = (_e53.xy * _e56);
    let _e58 = uv_1;
    let _e59 = textureSampleLevel(scene, sceneSampler, _e58, 0f);
    color_3 = _e59;
    let _e61 = unnamed.ambientOcclusionStrength;
    if (_e61 > 0f) {
        let _e63 = uv_1;
        param_6 = _e63;
        let _e64 = AmbientOcclusion_u0028_vf2_u003b((&param_6));
        let _e65 = color_3;
        let _e67 = (_e65.xyz * _e64);
        color_3[0u] = _e67.x;
        color_3[1u] = _e67.y;
        color_3[2u] = _e67.z;
    }
    glow_2 = vec3<f32>(0f, 0f, 0f);
    let _e75 = unnamed.bloomScale;
    if (_e75 > 0f) {
        let _e77 = uv_1;
        let _e78 = textureSampleLevel(bloom, bloomSampler, _e77, 0f);
        let _e81 = unnamed.bloomScale;
        glow_2 = (_e78.xyz * _e81);
    }
    let _e83 = color_3;
    param_7 = _e83.xyz;
    let _e85 = glow_2;
    param_8 = _e85;
    let _e86 = SceneToGradedDisplay_u0028_vf3_u003b_vf3_u003b((&param_7), (&param_8));
    color_3[0u] = _e86.x;
    color_3[1u] = _e86.y;
    color_3[2u] = _e86.z;
    let _e95 = unnamed.styleParameters[3u];
    if (_e95 > 0f) {
        let _e97 = color_3;
        param_9 = _e97.xyz;
        let _e99 = PlayerStyle_u0028_vf3_u003b((&param_9));
        color_3[0u] = _e99.x;
        color_3[1u] = _e99.y;
        color_3[2u] = _e99.z;
    }
    let _e107 = unnamed.ditherAmount;
    if (_e107 > 0f) {
        let _e110 = (*input).pos;
        param_10 = _e110.xy;
        let _e112 = DitherNoise_u0028_vf2_u003b((&param_10));
        let _e115 = unnamed.ditherAmount;
        let _e117 = color_3;
        let _e120 = (_e117.xyz + vec3(((_e112 - 0.5f) * _e115)));
        color_3[0u] = _e120.x;
        color_3[1u] = _e120.y;
        color_3[2u] = _e120.z;
    }
    let _e127 = color_3;
    return _e127;
}

fn main_1() {
    var input_1: FSInput;
    var param_11: FSInput;

    let _e45 = input_u002e_pos_1;
    input_1.pos = _e45;
    let _e47 = input_u002e_uv_1;
    input_1.uv = _e47;
    let _e49 = input_1;
    param_11 = _e49;
    let _e50 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b((&param_11));
    u0040_entryPointOutput = _e50;
    return;
}

@fragment 
fn main(@builtin(position) input_u002e_pos: vec4<f32>, @location(0) input_u002e_uv: vec2<f32>) -> @location(0) vec4<f32> {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_uv_1 = input_u002e_uv;
    main_1();
    let _e5 = u0040_entryPointOutput;
    return _e5;
}
