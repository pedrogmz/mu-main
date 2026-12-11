diagnostic(off, derivative_uniformity);

struct FSInput {
    pos: vec4<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
    fogFactor: f32,
}

struct FogUniforms {
    fogEnabled: u32,
    alphaDiscardEnabled: u32,
    alphaThreshold: f32,
    alphaToCoverage: u32,
    fogStart: f32,
    fogEnd: f32,
    fogColor: vec4<f32>,
}

@group(2) @binding(0) 
var tex: texture_2d<f32>;
@group(2) @binding(1) 
var s: sampler;
@group(3) @binding(0) 
var<uniform> unnamed: FogUniforms;
var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> input_u002e_color_1: vec4<f32>;
var<private> input_u002e_fogFactor_1: f32;
var<private> u0040_entryPointOutput: vec4<f32>;

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf2_u002d_vf4_u002d_f11_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var color: vec4<f32>;
    var edge: f32;

    let _e25 = (*input).uv;
    let _e26 = textureSample(tex, s, _e25);
    let _e28 = (*input).color;
    color = (_e26 * _e28);
    let _e31 = unnamed.alphaToCoverage;
    if (_e31 != 0u) {
        let _e34 = color[3u];
        let _e36 = unnamed.alphaThreshold;
        let _e39 = color[3u];
        let _e40 = fwidth(_e39);
        edge = clamp((((_e34 - _e36) / max(_e40, 0.0001f)) + 0.5f), 0f, 1f);
        let _e45 = edge;
        let _e47 = color[3u];
        color[3u] = (_e47 * _e45);
        let _e51 = color[3u];
        if (_e51 <= 0f) {
            discard;
        }
    } else {
        let _e54 = unnamed.alphaDiscardEnabled;
        let _e57 = color[3u];
        let _e59 = unnamed.alphaThreshold;
        if ((_e54 != 0u) && (_e57 <= _e59)) {
            discard;
        }
    }
    let _e63 = unnamed.fogEnabled;
    if (_e63 != 0u) {
        let _e66 = unnamed.fogColor;
        let _e68 = color;
        let _e71 = (*input).fogFactor;
        let _e73 = mix(_e66.xyz, _e68.xyz, vec3(_e71));
        color[0u] = _e73.x;
        color[1u] = _e73.y;
        color[2u] = _e73.z;
    }
    let _e80 = color;
    return _e80;
}

fn main_1() {
    var input_1: FSInput;
    var param: FSInput;

    let _e23 = input_u002e_pos_1;
    input_1.pos = _e23;
    let _e25 = input_u002e_uv_1;
    input_1.uv = _e25;
    let _e27 = input_u002e_color_1;
    input_1.color = _e27;
    let _e29 = input_u002e_fogFactor_1;
    input_1.fogFactor = _e29;
    let _e31 = input_1;
    param = _e31;
    let _e32 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf2_u002d_vf4_u002d_f11_u003b((&param));
    u0040_entryPointOutput = _e32;
    return;
}

@fragment 
fn main(@builtin(position) input_u002e_pos: vec4<f32>, @location(0) input_u002e_uv: vec2<f32>, @location(1) input_u002e_color: vec4<f32>, @location(2) input_u002e_fogFactor: f32) -> @location(0) vec4<f32> {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_uv_1 = input_u002e_uv;
    input_u002e_color_1 = input_u002e_color;
    input_u002e_fogFactor_1 = input_u002e_fogFactor;
    main_1();
    let _e9 = u0040_entryPointOutput;
    return _e9;
}
