diagnostic(off, derivative_uniformity);

struct FSInput {
    pos: vec4<f32>,
    uv: vec2<f32>,
}

struct BloomUniforms {
    sourceTexelSize: vec2<f32>,
    levelWeight: f32,
    padding: f32,
}

@group(3) @binding(0) 
var<uniform> unnamed: BloomUniforms;
@group(2) @binding(0) 
var source: texture_2d<f32>;
@group(2) @binding(1) 
var linearSampler: sampler;
var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> u0040_entryPointOutput: vec4<f32>;

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var halfTexel: vec2<f32>;
    var uv: vec2<f32>;
    var sum: vec3<f32>;

    let _e20 = unnamed.sourceTexelSize;
    halfTexel = (_e20 * 0.5f);
    let _e23 = (*input).uv;
    uv = _e23;
    let _e24 = uv;
    let _e26 = halfTexel[0u];
    let _e31 = textureSampleLevel(source, linearSampler, (_e24 + vec2<f32>((-(_e26) * 2f), 0f)), 0f);
    sum = _e31.xyz;
    let _e33 = uv;
    let _e35 = halfTexel[0u];
    let _e39 = textureSampleLevel(source, linearSampler, (_e33 + vec2<f32>((_e35 * 2f), 0f)), 0f);
    let _e41 = sum;
    sum = (_e41 + _e39.xyz);
    let _e43 = uv;
    let _e45 = halfTexel[1u];
    let _e50 = textureSampleLevel(source, linearSampler, (_e43 + vec2<f32>(0f, (-(_e45) * 2f))), 0f);
    let _e52 = sum;
    sum = (_e52 + _e50.xyz);
    let _e54 = uv;
    let _e56 = halfTexel[1u];
    let _e60 = textureSampleLevel(source, linearSampler, (_e54 + vec2<f32>(0f, (_e56 * 2f))), 0f);
    let _e62 = sum;
    sum = (_e62 + _e60.xyz);
    let _e64 = uv;
    let _e66 = halfTexel[0u];
    let _e69 = halfTexel[1u];
    let _e73 = textureSampleLevel(source, linearSampler, (_e64 + vec2<f32>(-(_e66), -(_e69))), 0f);
    let _e76 = sum;
    sum = (_e76 + (_e73.xyz * 2f));
    let _e78 = uv;
    let _e80 = halfTexel[0u];
    let _e82 = halfTexel[1u];
    let _e86 = textureSampleLevel(source, linearSampler, (_e78 + vec2<f32>(_e80, -(_e82))), 0f);
    let _e89 = sum;
    sum = (_e89 + (_e86.xyz * 2f));
    let _e91 = uv;
    let _e93 = halfTexel[0u];
    let _e96 = halfTexel[1u];
    let _e99 = textureSampleLevel(source, linearSampler, (_e91 + vec2<f32>(-(_e93), _e96)), 0f);
    let _e102 = sum;
    sum = (_e102 + (_e99.xyz * 2f));
    let _e104 = uv;
    let _e106 = halfTexel[0u];
    let _e108 = halfTexel[1u];
    let _e111 = textureSampleLevel(source, linearSampler, (_e104 + vec2<f32>(_e106, _e108)), 0f);
    let _e114 = sum;
    sum = (_e114 + (_e111.xyz * 2f));
    let _e116 = sum;
    let _e120 = unnamed.levelWeight;
    let _e121 = ((_e116 / vec3(12f)) * _e120);
    return vec4<f32>(_e121.x, _e121.y, _e121.z, 1f);
}

fn main_1() {
    var input_1: FSInput;
    var param: FSInput;

    let _e17 = input_u002e_pos_1;
    input_1.pos = _e17;
    let _e19 = input_u002e_uv_1;
    input_1.uv = _e19;
    let _e21 = input_1;
    param = _e21;
    let _e22 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b((&param));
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
