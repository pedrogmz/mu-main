struct VSInput {
    pos: vec3<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
}

struct VSOutput {
    pos: vec4<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
    fogFactor: f32,
    eyeDepth: f32,
}

struct Transform {
    mvp: mat4x4<f32>,
    fogStart: f32,
    fogEnd: f32,
    fogPad: vec2<f32>,
}

struct VertexOutput {
    @builtin(position) member: vec4<f32>,
    @location(0) member_1: vec2<f32>,
    @location(1) member_2: vec4<f32>,
    @location(2) member_3: f32,
    @location(3) member_4: f32,
}

@group(1) @binding(0) 
var<uniform> unnamed: Transform;
var<private> input_u002e_pos_1: vec3<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> input_u002e_color_1: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_pos: vec4<f32> = vec4<f32>(0f, 0f, 0f, 1f);
var<private> u0040_entryPointOutput_u002e_uv: vec2<f32>;
var<private> u0040_entryPointOutput_u002e_color: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_fogFactor: f32;
var<private> u0040_entryPointOutput_u002e_eyeDepth: f32;

fn u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf2_u002d_vf41_u003b(input: ptr<function, VSInput>) -> VSOutput {
    var o: VSOutput;
    var dist: f32;
    var range: f32;

    let _e25 = (*input).pos;
    let _e31 = unnamed.mvp;
    o.pos = (vec4<f32>(_e25.x, _e25.y, _e25.z, 1f) * transpose(_e31));
    let _e36 = (*input).uv;
    o.uv = _e36;
    let _e39 = (*input).color;
    o.color = _e39;
    let _e43 = o.pos[3u];
    dist = abs(_e43);
    let _e46 = unnamed.fogEnd;
    let _e48 = unnamed.fogStart;
    range = (_e46 - _e48);
    let _e50 = range;
    let _e53 = unnamed.fogEnd;
    let _e54 = dist;
    let _e56 = range;
    o.fogFactor = select(1f, clamp(((_e53 - _e54) / _e56), 0f, 1f), (_e50 > 0.001f));
    let _e61 = dist;
    o.eyeDepth = _e61;
    let _e63 = o;
    return _e63;
}

fn main_1() {
    var input_1: VSInput;
    var flattenTemp: VSOutput;
    var param: VSInput;

    let _e23 = input_u002e_pos_1;
    input_1.pos = _e23;
    let _e25 = input_u002e_uv_1;
    input_1.uv = _e25;
    let _e27 = input_u002e_color_1;
    input_1.color = _e27;
    let _e29 = input_1;
    param = _e29;
    let _e30 = u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf2_u002d_vf41_u003b((&param));
    flattenTemp = _e30;
    let _e32 = flattenTemp.pos;
    u0040_entryPointOutput_u002e_pos = _e32;
    let _e34 = flattenTemp.uv;
    u0040_entryPointOutput_u002e_uv = _e34;
    let _e36 = flattenTemp.color;
    u0040_entryPointOutput_u002e_color = _e36;
    let _e38 = flattenTemp.fogFactor;
    u0040_entryPointOutput_u002e_fogFactor = _e38;
    let _e40 = flattenTemp.eyeDepth;
    u0040_entryPointOutput_u002e_eyeDepth = _e40;
    return;
}

@vertex 
fn main(@location(0) input_u002e_pos: vec3<f32>, @location(1) input_u002e_uv: vec2<f32>, @location(2) input_u002e_color: vec4<f32>) -> VertexOutput {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_uv_1 = input_u002e_uv;
    input_u002e_color_1 = input_u002e_color;
    main_1();
    let _e11 = u0040_entryPointOutput_u002e_pos;
    let _e12 = u0040_entryPointOutput_u002e_uv;
    let _e13 = u0040_entryPointOutput_u002e_color;
    let _e14 = u0040_entryPointOutput_u002e_fogFactor;
    let _e15 = u0040_entryPointOutput_u002e_eyeDepth;
    return VertexOutput(_e11, _e12, _e13, _e14, _e15);
}
