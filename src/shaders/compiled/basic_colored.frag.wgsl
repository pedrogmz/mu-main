diagnostic(off, derivative_uniformity);

struct FSInput {
    pos: vec4<f32>,
    color: vec4<f32>,
}

var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_color_1: vec4<f32>;
var<private> u0040_entryPointOutput: vec4<f32>;

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf41_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    let _e7 = (*input).color;
    return _e7;
}

fn main_1() {
    var input_1: FSInput;
    var param: FSInput;

    let _e7 = input_u002e_pos_1;
    input_1.pos = _e7;
    let _e9 = input_u002e_color_1;
    input_1.color = _e9;
    let _e11 = input_1;
    param = _e11;
    let _e12 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf41_u003b((&param));
    u0040_entryPointOutput = _e12;
    return;
}

@fragment 
fn main(@builtin(position) input_u002e_pos: vec4<f32>, @location(0) input_u002e_color: vec4<f32>) -> @location(0) vec4<f32> {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_color_1 = input_u002e_color;
    main_1();
    let _e5 = u0040_entryPointOutput;
    return _e5;
}
