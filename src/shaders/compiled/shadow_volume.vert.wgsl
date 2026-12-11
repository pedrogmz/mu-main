struct VSInput {
    pos: vec3<f32>,
}

struct MVP {
    mvp: mat4x4<f32>,
}

@group(1) @binding(0) 
var<uniform> unnamed: MVP;
var<private> input_u002e_pos_1: vec3<f32>;
var<private> u0040_entryPointOutput: vec4<f32> = vec4<f32>(0f, 0f, 0f, 1f);

fn u0040_main_u0028_struct_u002d_VSInput_u002d_vf31_u003b(input: ptr<function, VSInput>) -> vec4<f32> {
    let _e7 = (*input).pos;
    let _e13 = unnamed.mvp;
    return (vec4<f32>(_e7.x, _e7.y, _e7.z, 1f) * transpose(_e13));
}

fn main_1() {
    var input_1: VSInput;
    var param: VSInput;

    let _e7 = input_u002e_pos_1;
    input_1.pos = _e7;
    let _e9 = input_1;
    param = _e9;
    let _e10 = u0040_main_u0028_struct_u002d_VSInput_u002d_vf31_u003b((&param));
    u0040_entryPointOutput = _e10;
    return;
}

@vertex 
fn main(@location(0) input_u002e_pos: vec3<f32>) -> @builtin(position) vec4<f32> {
    input_u002e_pos_1 = input_u002e_pos;
    main_1();
    let _e3 = u0040_entryPointOutput;
    return _e3;
}
