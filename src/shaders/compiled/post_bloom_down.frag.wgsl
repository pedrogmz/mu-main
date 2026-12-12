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

fn Finite_u0028_vf3_u003b(value: ptr<function, vec3<f32>>) -> vec3<f32> {
    var keep: vec3<u32>;

    let _e24 = (*value);
    keep = (select(vec3<u32>(0u, 0u, 0u), vec3<u32>(1u, 1u, 1u), ((bitcast<vec3<u32>>(_e24) & vec3<u32>(2147483647u, 2147483647u, 2147483647u)) < vec3<u32>(2139095040u, 2139095040u, 2139095040u))) * vec3(4294967295u));
    let _e31 = (*value);
    let _e33 = keep;
    return bitcast<vec3<f32>>((bitcast<vec3<u32>>(_e31) & _e33));
}

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var halfTexel: vec2<f32>;
    var sum: vec3<f32>;
    var param: vec3<f32>;
    var param_1: vec3<f32>;
    var param_2: vec3<f32>;
    var param_3: vec3<f32>;
    var param_4: vec3<f32>;

    let _e31 = unnamed.sourceTexelSize;
    halfTexel = (_e31 * 0.5f);
    let _e34 = (*input).uv;
    let _e35 = textureSampleLevel(source, linearSampler, _e34, 0f);
    param = _e35.xyz;
    let _e37 = Finite_u0028_vf3_u003b((&param));
    sum = (_e37 * 4f);
    let _e40 = (*input).uv;
    let _e41 = halfTexel;
    let _e43 = textureSampleLevel(source, linearSampler, (_e40 - _e41), 0f);
    param_1 = _e43.xyz;
    let _e45 = Finite_u0028_vf3_u003b((&param_1));
    let _e46 = sum;
    sum = (_e46 + _e45);
    let _e49 = (*input).uv;
    let _e50 = halfTexel;
    let _e52 = textureSampleLevel(source, linearSampler, (_e49 + _e50), 0f);
    param_2 = _e52.xyz;
    let _e54 = Finite_u0028_vf3_u003b((&param_2));
    let _e55 = sum;
    sum = (_e55 + _e54);
    let _e58 = (*input).uv;
    let _e60 = halfTexel[0u];
    let _e62 = halfTexel[1u];
    let _e66 = textureSampleLevel(source, linearSampler, (_e58 + vec2<f32>(_e60, -(_e62))), 0f);
    param_3 = _e66.xyz;
    let _e68 = Finite_u0028_vf3_u003b((&param_3));
    let _e69 = sum;
    sum = (_e69 + _e68);
    let _e72 = (*input).uv;
    let _e74 = halfTexel[0u];
    let _e76 = halfTexel[1u];
    let _e80 = textureSampleLevel(source, linearSampler, (_e72 - vec2<f32>(_e74, -(_e76))), 0f);
    param_4 = _e80.xyz;
    let _e82 = Finite_u0028_vf3_u003b((&param_4));
    let _e83 = sum;
    sum = (_e83 + _e82);
    let _e85 = sum;
    let _e87 = (_e85 / vec3(8f));
    return vec4<f32>(_e87.x, _e87.y, _e87.z, 1f);
}

fn main_1() {
    var input_1: FSInput;
    var param_5: FSInput;

    let _e24 = input_u002e_pos_1;
    input_1.pos = _e24;
    let _e26 = input_u002e_uv_1;
    input_1.uv = _e26;
    let _e28 = input_1;
    param_5 = _e28;
    let _e29 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b((&param_5));
    u0040_entryPointOutput = _e29;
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
