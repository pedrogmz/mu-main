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

    let _e23 = (*value);
    keep = (select(vec3<u32>(0u, 0u, 0u), vec3<u32>(1u, 1u, 1u), ((bitcast<vec3<u32>>(_e23) & vec3<u32>(2147483647u, 2147483647u, 2147483647u)) < vec3<u32>(2139095040u, 2139095040u, 2139095040u))) * vec3(4294967295u));
    let _e30 = (*value);
    let _e32 = keep;
    return bitcast<vec3<f32>>((bitcast<vec3<u32>>(_e30) & _e32));
}

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var halfTexel: vec2<f32>;
    var sum: vec3<f32>;
    var param: vec3<f32>;
    var param_1: vec3<f32>;
    var param_2: vec3<f32>;
    var param_3: vec3<f32>;
    var param_4: vec3<f32>;

    let _e30 = unnamed.sourceTexelSize;
    halfTexel = (_e30 * 0.5f);
    let _e33 = (*input).uv;
    let _e34 = textureSample(source, linearSampler, _e33);
    param = _e34.xyz;
    let _e36 = Finite_u0028_vf3_u003b((&param));
    sum = (_e36 * 4f);
    let _e39 = (*input).uv;
    let _e40 = halfTexel;
    let _e42 = textureSample(source, linearSampler, (_e39 - _e40));
    param_1 = _e42.xyz;
    let _e44 = Finite_u0028_vf3_u003b((&param_1));
    let _e45 = sum;
    sum = (_e45 + _e44);
    let _e48 = (*input).uv;
    let _e49 = halfTexel;
    let _e51 = textureSample(source, linearSampler, (_e48 + _e49));
    param_2 = _e51.xyz;
    let _e53 = Finite_u0028_vf3_u003b((&param_2));
    let _e54 = sum;
    sum = (_e54 + _e53);
    let _e57 = (*input).uv;
    let _e59 = halfTexel[0u];
    let _e61 = halfTexel[1u];
    let _e65 = textureSample(source, linearSampler, (_e57 + vec2<f32>(_e59, -(_e61))));
    param_3 = _e65.xyz;
    let _e67 = Finite_u0028_vf3_u003b((&param_3));
    let _e68 = sum;
    sum = (_e68 + _e67);
    let _e71 = (*input).uv;
    let _e73 = halfTexel[0u];
    let _e75 = halfTexel[1u];
    let _e79 = textureSample(source, linearSampler, (_e71 - vec2<f32>(_e73, -(_e75))));
    param_4 = _e79.xyz;
    let _e81 = Finite_u0028_vf3_u003b((&param_4));
    let _e82 = sum;
    sum = (_e82 + _e81);
    let _e84 = sum;
    let _e86 = (_e84 / vec3(8f));
    return vec4<f32>(_e86.x, _e86.y, _e86.z, 1f);
}

fn main_1() {
    var input_1: FSInput;
    var param_5: FSInput;

    let _e23 = input_u002e_pos_1;
    input_1.pos = _e23;
    let _e25 = input_u002e_uv_1;
    input_1.uv = _e25;
    let _e27 = input_1;
    param_5 = _e27;
    let _e28 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b((&param_5));
    u0040_entryPointOutput = _e28;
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
