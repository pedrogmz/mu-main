diagnostic(off, derivative_uniformity);

struct FSInput {
    pos: vec4<f32>,
    uv: vec2<f32>,
}

struct RcasUniforms {
    sharpness: f32,
    maxX: f32,
    maxY: f32,
    padding: f32,
}

@group(3) @binding(0) 
var<uniform> unnamed: RcasUniforms;
@group(2) @binding(0) 
var source: texture_2d<f32>;
@group(2) @binding(1) 
var sourceSampler: sampler;
var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> u0040_entryPointOutput: vec4<f32>;

fn Max3_u0028_f1_u003b_f1_u003b_f1_u003b(a: ptr<function, f32>, b: ptr<function, f32>, c: ptr<function, f32>) -> f32 {
    let _e30 = (*a);
    let _e31 = (*b);
    let _e32 = (*c);
    return max(_e30, max(_e31, _e32));
}

fn Max3_u0028_vf3_u003b_vf3_u003b_vf3_u003b(a_1: ptr<function, vec3<f32>>, b_1: ptr<function, vec3<f32>>, c_1: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e30 = (*a_1);
    let _e31 = (*b_1);
    let _e32 = (*c_1);
    return max(_e30, max(_e31, _e32));
}

fn Min3_u0028_vf3_u003b_vf3_u003b_vf3_u003b(a_2: ptr<function, vec3<f32>>, b_2: ptr<function, vec3<f32>>, c_2: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e30 = (*a_2);
    let _e31 = (*b_2);
    let _e32 = (*c_2);
    return min(_e30, min(_e31, _e32));
}

fn Load_u0028_vi2_u003b(position: ptr<function, vec2<i32>>) -> vec3<f32> {
    var clamped: vec2<i32>;

    let _e29 = (*position);
    let _e31 = unnamed.maxX;
    let _e34 = unnamed.maxY;
    clamped = clamp(_e29, vec2<i32>(0i, 0i), vec2<i32>(i32(_e31), i32(_e34)));
    let _e38 = clamped;
    let _e43 = clamped;
    let _e48 = textureLoad(source, vec3<i32>(_e38.x, _e38.y, 0i).xy, vec3<i32>(_e43.x, _e43.y, 0i).z);
    return _e48.xyz;
}

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var sp: vec2<i32>;
    var b_3: vec3<f32>;
    var param: vec2<i32>;
    var d: vec3<f32>;
    var param_1: vec2<i32>;
    var e: vec3<f32>;
    var f: vec3<f32>;
    var param_2: vec2<i32>;
    var h: vec3<f32>;
    var param_3: vec2<i32>;
    var min4_: vec3<f32>;
    var param_4: vec3<f32>;
    var param_5: vec3<f32>;
    var param_6: vec3<f32>;
    var max4_: vec3<f32>;
    var param_7: vec3<f32>;
    var param_8: vec3<f32>;
    var param_9: vec3<f32>;
    var hitMin: vec3<f32>;
    var hitMax: vec3<f32>;
    var lobeRgb: vec3<f32>;
    var lobe: f32;
    var param_10: f32;
    var param_11: f32;
    var param_12: f32;

    let _e54 = (*input).pos;
    sp = vec2<i32>(_e54.xy);
    let _e57 = sp;
    param = (_e57 + vec2<i32>(0i, -1i));
    let _e59 = Load_u0028_vi2_u003b((&param));
    b_3 = _e59;
    let _e60 = sp;
    param_1 = (_e60 + vec2<i32>(-1i, 0i));
    let _e62 = Load_u0028_vi2_u003b((&param_1));
    d = _e62;
    let _e64 = (*input).uv;
    let _e65 = textureSampleLevel(source, sourceSampler, _e64, 0f);
    e = _e65.xyz;
    let _e67 = sp;
    param_2 = (_e67 + vec2<i32>(1i, 0i));
    let _e69 = Load_u0028_vi2_u003b((&param_2));
    f = _e69;
    let _e70 = sp;
    param_3 = (_e70 + vec2<i32>(0i, 1i));
    let _e72 = Load_u0028_vi2_u003b((&param_3));
    h = _e72;
    let _e73 = b_3;
    param_4 = _e73;
    let _e74 = d;
    param_5 = _e74;
    let _e75 = f;
    param_6 = _e75;
    let _e76 = Min3_u0028_vf3_u003b_vf3_u003b_vf3_u003b((&param_4), (&param_5), (&param_6));
    let _e77 = h;
    min4_ = min(_e76, _e77);
    let _e79 = b_3;
    param_7 = _e79;
    let _e80 = d;
    param_8 = _e80;
    let _e81 = f;
    param_9 = _e81;
    let _e82 = Max3_u0028_vf3_u003b_vf3_u003b_vf3_u003b((&param_7), (&param_8), (&param_9));
    let _e83 = h;
    max4_ = max(_e82, _e83);
    let _e85 = min4_;
    let _e86 = e;
    let _e88 = max4_;
    hitMin = (min(_e85, _e86) / max((_e88 * 4f), vec3<f32>(0.000015258789f, 0.000015258789f, 0.000015258789f)));
    let _e92 = max4_;
    let _e93 = e;
    let _e97 = min4_;
    hitMax = ((vec3(1f) - max(_e92, _e93)) / min(((_e97 * 4f) - vec3(4f)), vec3<f32>(-0.000015258789f, -0.000015258789f, -0.000015258789f)));
    let _e103 = hitMin;
    let _e105 = hitMax;
    lobeRgb = max(-(_e103), _e105);
    let _e108 = lobeRgb[0u];
    param_10 = _e108;
    let _e110 = lobeRgb[1u];
    param_11 = _e110;
    let _e112 = lobeRgb[2u];
    param_12 = _e112;
    let _e113 = Max3_u0028_f1_u003b_f1_u003b_f1_u003b((&param_10), (&param_11), (&param_12));
    let _e117 = unnamed.sharpness;
    lobe = (max(-0.1875f, min(_e113, 0f)) * _e117);
    let _e119 = lobe;
    let _e120 = b_3;
    let _e121 = d;
    let _e123 = f;
    let _e125 = h;
    let _e128 = e;
    let _e130 = lobe;
    let _e134 = ((((((_e120 + _e121) + _e123) + _e125) * _e119) + _e128) / vec3(((4f * _e130) + 1f)));
    return vec4<f32>(_e134.x, _e134.y, _e134.z, 1f);
}

fn main_1() {
    var input_1: FSInput;
    var param_13: FSInput;

    let _e29 = input_u002e_pos_1;
    input_1.pos = _e29;
    let _e31 = input_u002e_uv_1;
    input_1.uv = _e31;
    let _e33 = input_1;
    param_13 = _e33;
    let _e34 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b((&param_13));
    u0040_entryPointOutput = _e34;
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
