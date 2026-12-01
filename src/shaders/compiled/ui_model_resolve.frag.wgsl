diagnostic(off, derivative_uniformity);

struct FSInput {
    pos: vec4<f32>,
    uv: vec2<f32>,
}

struct UiModelUniforms {
    toneMapKnee: f32,
    padding0_: f32,
    padding1_: f32,
    padding2_: f32,
    toneMapParameters: vec4<f32>,
}

@group(2) @binding(0) 
var atlas: texture_2d<f32>;
@group(2) @binding(1) 
var atlasSampler: sampler;
var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> u0040_entryPointOutput: vec4<f32>;
@group(3) @binding(0) 
var<uniform> unnamed: UiModelUniforms;

fn ToneMapChannel_u0028_f1_u003b(value: ptr<function, f32>) -> f32 {
    var range: f32;

    let _e18 = unnamed.toneMapKnee;
    range = (1f - _e18);
    let _e20 = (*value);
    let _e22 = unnamed.toneMapKnee;
    let _e25 = unnamed.toneMapKnee;
    let _e26 = range;
    let _e27 = (*value);
    let _e29 = unnamed.toneMapKnee;
    let _e32 = range;
    let _e38 = (*value);
    return select(_e38, (_e25 + (_e26 * (1f - exp((-((_e27 - _e29)) / _e32))))), (_e20 > _e22));
}

fn SceneToDisplay_u0028_vf3_u003b_vf3_u003b(color: ptr<function, vec3<f32>>, glow: ptr<function, vec3<f32>>) -> vec3<f32> {
    var param: f32;
    var param_1: f32;
    var param_2: f32;

    let _e21 = unnamed.toneMapKnee;
    if (_e21 < 1f) {
        let _e23 = (*color);
        (*color) = max(_e23, vec3<f32>(0f, 0f, 0f));
        let _e26 = (*color)[0u];
        param = _e26;
        let _e27 = ToneMapChannel_u0028_f1_u003b((&param));
        let _e29 = (*color)[1u];
        param_1 = _e29;
        let _e30 = ToneMapChannel_u0028_f1_u003b((&param_1));
        let _e32 = (*color)[2u];
        param_2 = _e32;
        let _e33 = ToneMapChannel_u0028_f1_u003b((&param_2));
        (*color) = vec3<f32>(_e27, _e30, _e33);
    }
    let _e35 = (*glow);
    if any((_e35 > vec3<f32>(0f, 0f, 0f))) {
        let _e38 = (*color);
        let _e41 = (*glow);
        (*color) = (vec3(1f) - ((vec3(1f) - _e38) * (vec3(1f) - clamp(_e41, vec3(0f), vec3(1f)))));
    }
    let _e50 = (*color);
    return _e50;
}

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var color_1: vec4<f32>;
    var param_3: vec3<f32>;
    var param_4: vec3<f32>;

    let _e20 = (*input).uv;
    let _e21 = textureSample(atlas, atlasSampler, _e20);
    color_1 = _e21;
    let _e22 = color_1;
    param_3 = _e22.xyz;
    param_4 = vec3<f32>(0f, 0f, 0f);
    let _e24 = SceneToDisplay_u0028_vf3_u003b_vf3_u003b((&param_3), (&param_4));
    let _e26 = color_1[3u];
    return vec4<f32>(_e24.x, _e24.y, _e24.z, clamp(_e26, 0f, 1f));
}

fn main_1() {
    var input_1: FSInput;
    var param_5: FSInput;

    let _e17 = input_u002e_pos_1;
    input_1.pos = _e17;
    let _e19 = input_u002e_uv_1;
    input_1.uv = _e19;
    let _e21 = input_1;
    param_5 = _e21;
    let _e22 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b((&param_5));
    u0040_entryPointOutput = _e22;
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
