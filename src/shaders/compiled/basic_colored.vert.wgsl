struct VSInput {
    pos: vec2<f32>,
    color: vec4<f32>,
}

struct VSOutput {
    pos: vec4<f32>,
    color: vec4<f32>,
}

struct ScreenSize {
    screenSize: vec2<f32>,
    pad: vec2<f32>,
}

struct VertexOutput {
    @builtin(position) member: vec4<f32>,
    @location(0) member_1: vec4<f32>,
}

@group(1) @binding(0) 
var<uniform> unnamed: ScreenSize;
var<private> input_u002e_pos_1: vec2<f32>;
var<private> input_u002e_color_1: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_pos: vec4<f32> = vec4<f32>(0f, 0f, 0f, 1f);
var<private> u0040_entryPointOutput_u002e_color: vec4<f32>;

fn u0040_main_u0028_struct_u002d_VSInput_u002d_vf2_u002d_vf41_u003b(input: ptr<function, VSInput>) -> VSOutput {
    var o: VSOutput;

    let _e17 = (*input).pos;
    let _e19 = unnamed.screenSize;
    let _e22 = (((_e17 / _e19) * vec2<f32>(2f, -2f)) + vec2<f32>(-1f, 1f));
    o.pos = vec4<f32>(_e22.x, _e22.y, 0f, 1f);
    let _e28 = (*input).color;
    o.color = _e28;
    let _e30 = o;
    return _e30;
}

fn main_1() {
    var input_1: VSInput;
    var flattenTemp: VSOutput;
    var param: VSInput;

    let _e17 = input_u002e_pos_1;
    input_1.pos = _e17;
    let _e19 = input_u002e_color_1;
    input_1.color = _e19;
    let _e21 = input_1;
    param = _e21;
    let _e22 = u0040_main_u0028_struct_u002d_VSInput_u002d_vf2_u002d_vf41_u003b((&param));
    flattenTemp = _e22;
    let _e24 = flattenTemp.pos;
    u0040_entryPointOutput_u002e_pos = _e24;
    let _e26 = flattenTemp.color;
    u0040_entryPointOutput_u002e_color = _e26;
    return;
}

@vertex 
fn main(@location(0) input_u002e_pos: vec2<f32>, @location(1) input_u002e_color: vec4<f32>) -> VertexOutput {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_color_1 = input_u002e_color;
    main_1();
    let _e6 = u0040_entryPointOutput_u002e_pos;
    let _e7 = u0040_entryPointOutput_u002e_color;
    return VertexOutput(_e6, _e7);
}
