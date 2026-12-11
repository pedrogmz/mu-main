struct VSInput {
    pos: vec3<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
    normal: vec3<f32>,
}

struct VSOutput {
    pos: vec4<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
    fogFactor: f32,
    eyeDepth: f32,
    worldPosition: vec3<f32>,
    darkening: vec3<f32>,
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
    @location(4) member_5: vec3<f32>,
    @location(5) member_6: vec3<f32>,
}

@group(1) @binding(0) 
var<uniform> unnamed: Transform;
var<private> input_u002e_pos_1: vec3<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> input_u002e_color_1: vec4<f32>;
var<private> input_u002e_normal_1: vec3<f32>;
var<private> u0040_entryPointOutput_u002e_pos: vec4<f32> = vec4<f32>(0f, 0f, 0f, 1f);
var<private> u0040_entryPointOutput_u002e_uv: vec2<f32>;
var<private> u0040_entryPointOutput_u002e_color: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_fogFactor: f32;
var<private> u0040_entryPointOutput_u002e_eyeDepth: f32;
var<private> u0040_entryPointOutput_u002e_worldPosition: vec3<f32>;
var<private> u0040_entryPointOutput_u002e_darkening: vec3<f32>;

fn u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf2_u002d_vf4_u002d_vf31_u003b(input: ptr<function, VSInput>) -> VSOutput {
    var o: VSOutput;
    var dist: f32;
    var range: f32;

    let _e31 = (*input).pos;
    let _e37 = unnamed.mvp;
    o.pos = (vec4<f32>(_e31.x, _e31.y, _e31.z, 1f) * transpose(_e37));
    let _e42 = (*input).uv;
    o.uv = _e42;
    let _e45 = (*input).color;
    o.color = _e45;
    let _e49 = o.pos[3u];
    dist = abs(_e49);
    let _e52 = unnamed.fogEnd;
    let _e54 = unnamed.fogStart;
    range = (_e52 - _e54);
    let _e56 = range;
    let _e59 = unnamed.fogEnd;
    let _e60 = dist;
    let _e62 = range;
    o.fogFactor = select(1f, clamp(((_e59 - _e60) / _e62), 0f, 1f), (_e56 > 0.001f));
    let _e67 = dist;
    o.eyeDepth = _e67;
    let _e70 = (*input).pos;
    o.worldPosition = _e70;
    let _e73 = (*input).normal;
    o.darkening = (_e73 - vec3<f32>(0f, 0f, 1f));
    let _e76 = o;
    return _e76;
}

fn main_1() {
    var input_1: VSInput;
    var flattenTemp: VSOutput;
    var param: VSInput;

    let _e29 = input_u002e_pos_1;
    input_1.pos = _e29;
    let _e31 = input_u002e_uv_1;
    input_1.uv = _e31;
    let _e33 = input_u002e_color_1;
    input_1.color = _e33;
    let _e35 = input_u002e_normal_1;
    input_1.normal = _e35;
    let _e37 = input_1;
    param = _e37;
    let _e38 = u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf2_u002d_vf4_u002d_vf31_u003b((&param));
    flattenTemp = _e38;
    let _e40 = flattenTemp.pos;
    u0040_entryPointOutput_u002e_pos = _e40;
    let _e42 = flattenTemp.uv;
    u0040_entryPointOutput_u002e_uv = _e42;
    let _e44 = flattenTemp.color;
    u0040_entryPointOutput_u002e_color = _e44;
    let _e46 = flattenTemp.fogFactor;
    u0040_entryPointOutput_u002e_fogFactor = _e46;
    let _e48 = flattenTemp.eyeDepth;
    u0040_entryPointOutput_u002e_eyeDepth = _e48;
    let _e50 = flattenTemp.worldPosition;
    u0040_entryPointOutput_u002e_worldPosition = _e50;
    let _e52 = flattenTemp.darkening;
    u0040_entryPointOutput_u002e_darkening = _e52;
    return;
}

@vertex 
fn main(@location(0) input_u002e_pos: vec3<f32>, @location(1) input_u002e_uv: vec2<f32>, @location(2) input_u002e_color: vec4<f32>, @location(3) input_u002e_normal: vec3<f32>) -> VertexOutput {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_uv_1 = input_u002e_uv;
    input_u002e_color_1 = input_u002e_color;
    input_u002e_normal_1 = input_u002e_normal;
    main_1();
    let _e15 = u0040_entryPointOutput_u002e_pos;
    let _e16 = u0040_entryPointOutput_u002e_uv;
    let _e17 = u0040_entryPointOutput_u002e_color;
    let _e18 = u0040_entryPointOutput_u002e_fogFactor;
    let _e19 = u0040_entryPointOutput_u002e_eyeDepth;
    let _e20 = u0040_entryPointOutput_u002e_worldPosition;
    let _e21 = u0040_entryPointOutput_u002e_darkening;
    return VertexOutput(_e15, _e16, _e17, _e18, _e19, _e20, _e21);
}
