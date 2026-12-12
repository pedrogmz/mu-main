diagnostic(off, derivative_uniformity);

struct FSInput {
    pos: vec4<f32>,
    uv: vec2<f32>,
}

struct AmbientOcclusion {
    projection: mat4x4<f32>,
    inverseProjection: mat4x4<f32>,
    depthTexelSize: vec2<f32>,
    radius: f32,
    padding: f32,
}

@group(2) @binding(0) 
var depthTexture: texture_2d<f32>;
@group(2) @binding(1) 
var depthSampler: sampler;
@group(3) @binding(0) 
var<uniform> unnamed: AmbientOcclusion;
@group(2) @binding(2) 
var occlusionTexture: texture_2d<f32>;
@group(2) @binding(3) 
var occlusionSampler: sampler;
var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> u0040_entryPointOutput: vec4<f32>;

fn ViewDistance_u0028_vf2_u003b(uv: ptr<function, vec2<f32>>) -> f32 {
    var depth: f32;
    var view: vec4<f32>;

    let _e30 = (*uv);
    let _e31 = textureSampleLevel(depthTexture, depthSampler, _e30, 0f);
    depth = _e31.x;
    let _e34 = (*uv)[0u];
    let _e38 = (*uv)[1u];
    let _e41 = depth;
    let _e44 = unnamed.inverseProjection;
    view = (vec4<f32>(((_e34 * 2f) - 1f), (1f - (_e38 * 2f)), _e41, 1f) * transpose(_e44));
    let _e48 = view[2u];
    let _e51 = view[3u];
    return (-(_e48) / _e51);
}

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var here: f32;
    var param: vec2<f32>;
    var occlusionTexelSize: vec2<f32>;
    var texel: vec2<f32>;
    var corner: vec2<f32>;
    var along: vec2<f32>;
    var blended: vec4<f32>;
    var furthest: f32;
    var i: i32;
    var step_: vec2<f32>;
    var at: vec2<f32>;
    var values: array<vec4<f32>, 4>;
    var theres: array<f32, 4>;
    var param_1: vec2<f32>;
    var bilinears: array<f32, 4>;
    var dx: vec2<f32>;
    var dy: vec2<f32>;
    var slope: f32;
    var param_2: vec2<f32>;
    var param_3: vec2<f32>;
    var param_4: vec2<f32>;
    var param_5: vec2<f32>;
    var tolerance: f32;
    var sum: vec4<f32>;
    var weightSum: f32;
    var j: i32;
    var off: f32;
    var weight: f32;

    let _e57 = (*input).uv;
    param = _e57;
    let _e58 = ViewDistance_u0028_vf2_u003b((&param));
    here = _e58;
    let _e60 = unnamed.depthTexelSize;
    occlusionTexelSize = (_e60 * 2f);
    let _e63 = (*input).uv;
    let _e64 = occlusionTexelSize;
    texel = ((_e63 / _e64) - vec2(0.5f));
    let _e68 = texel;
    corner = floor(_e68);
    let _e70 = texel;
    let _e71 = corner;
    along = (_e70 - _e71);
    blended = vec4<f32>(0f, 0f, 0f, 0f);
    furthest = 0f;
    i = 0i;
    loop {
        let _e73 = i;
        if (_e73 < 4i) {
            let _e75 = i;
            let _e78 = i;
            step_ = vec2<f32>(f32((_e75 & 1i)), f32((_e78 >> bitcast<u32>(1i))));
            let _e83 = corner;
            let _e84 = step_;
            let _e88 = occlusionTexelSize;
            at = (((_e83 + _e84) + vec2(0.5f)) * _e88);
            let _e90 = i;
            let _e91 = at;
            let _e92 = textureSampleLevel(occlusionTexture, occlusionSampler, _e91, 0f);
            values[_e90] = _e92;
            let _e94 = i;
            let _e95 = at;
            let _e97 = unnamed.depthTexelSize;
            let _e105 = unnamed.depthTexelSize;
            param_1 = ((floor(((_e95 / _e97) + vec2(0.25f))) + vec2(0.5f)) * _e105);
            let _e107 = ViewDistance_u0028_vf2_u003b((&param_1));
            theres[_e94] = _e107;
            let _e109 = i;
            let _e111 = along[0u];
            let _e114 = along[0u];
            let _e116 = step_[0u];
            let _e119 = along[1u];
            let _e122 = along[1u];
            let _e124 = step_[1u];
            bilinears[_e109] = (mix((1f - _e111), _e114, _e116) * mix((1f - _e119), _e122, _e124));
            let _e128 = i;
            let _e130 = values[_e128];
            let _e131 = i;
            let _e133 = bilinears[_e131];
            let _e135 = blended;
            blended = (_e135 + (_e130 * _e133));
            let _e137 = furthest;
            let _e138 = i;
            let _e140 = theres[_e138];
            let _e141 = here;
            furthest = max(_e137, abs((_e140 - _e141)));
            continue;
        } else {
            break;
        }
        continuing {
            let _e145 = i;
            i = (_e145 + 1i);
        }
    }
    let _e147 = furthest;
    let _e148 = here;
    if (_e147 <= (0.01f * _e148)) {
        let _e151 = blended;
        return _e151;
    }
    let _e154 = unnamed.depthTexelSize[0u];
    dx = vec2<f32>(_e154, 0f);
    let _e158 = unnamed.depthTexelSize[1u];
    dy = vec2<f32>(0f, _e158);
    let _e161 = (*input).uv;
    let _e162 = dx;
    param_2 = (_e161 + _e162);
    let _e164 = ViewDistance_u0028_vf2_u003b((&param_2));
    let _e165 = here;
    let _e169 = (*input).uv;
    let _e170 = dx;
    param_3 = (_e169 - _e170);
    let _e172 = ViewDistance_u0028_vf2_u003b((&param_3));
    let _e173 = here;
    let _e178 = (*input).uv;
    let _e179 = dy;
    param_4 = (_e178 + _e179);
    let _e181 = ViewDistance_u0028_vf2_u003b((&param_4));
    let _e182 = here;
    let _e186 = (*input).uv;
    let _e187 = dy;
    param_5 = (_e186 - _e187);
    let _e189 = ViewDistance_u0028_vf2_u003b((&param_5));
    let _e190 = here;
    slope = max(min(abs((_e164 - _e165)), abs((_e172 - _e173))), min(abs((_e181 - _e182)), abs((_e189 - _e190))));
    let _e195 = here;
    let _e197 = slope;
    tolerance = max((0.01f * _e195), (3f * _e197));
    sum = vec4<f32>(0f, 0f, 0f, 0f);
    weightSum = 0f;
    j = 0i;
    loop {
        let _e200 = j;
        if (_e200 < 4i) {
            let _e202 = j;
            let _e204 = theres[_e202];
            let _e205 = here;
            let _e208 = tolerance;
            off = (abs((_e204 - _e205)) / max(_e208, 0.001f));
            let _e211 = j;
            let _e213 = bilinears[_e211];
            let _e214 = off;
            let _e215 = off;
            weight = ((_e213 / (1f + (_e214 * _e215))) + 0.0001f);
            let _e220 = j;
            let _e222 = values[_e220];
            let _e223 = weight;
            let _e225 = sum;
            sum = (_e225 + (_e222 * _e223));
            let _e227 = weight;
            let _e228 = weightSum;
            weightSum = (_e228 + _e227);
            continue;
        } else {
            break;
        }
        continuing {
            let _e230 = j;
            j = (_e230 + 1i);
        }
    }
    let _e232 = sum;
    let _e233 = weightSum;
    return (_e232 / vec4(_e233));
}

fn main_1() {
    var input_1: FSInput;
    var param_6: FSInput;

    let _e29 = input_u002e_pos_1;
    input_1.pos = _e29;
    let _e31 = input_u002e_uv_1;
    input_1.uv = _e31;
    let _e33 = input_1;
    param_6 = _e33;
    let _e34 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b((&param_6));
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
