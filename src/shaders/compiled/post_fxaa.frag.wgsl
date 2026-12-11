diagnostic(off, derivative_uniformity);

struct FSInput {
    pos: vec4<f32>,
    uv: vec2<f32>,
}

struct FxaaUniforms {
    texelSize: vec2<f32>,
    subpixelStrength: f32,
    padding: f32,
}

@group(2) @binding(0) 
var image: texture_2d<f32>;
@group(2) @binding(1) 
var linearSampler: sampler;
@group(3) @binding(0) 
var<uniform> unnamed: FxaaUniforms;
var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> u0040_entryPointOutput: vec4<f32>;

fn SubpixelBlend_u0028_f1_u003b_f1_u003b_f1_u003b(lumaCentre: ptr<function, f32>, lumaRange: ptr<function, f32>, neighbourAverage: ptr<function, f32>) -> f32 {
    var contrast: f32;
    var smoothed: f32;

    let _e44 = (*neighbourAverage);
    let _e45 = (*lumaCentre);
    let _e48 = (*lumaRange);
    contrast = clamp((abs((_e44 - _e45)) / _e48), 0f, 1f);
    let _e51 = contrast;
    smoothed = smoothstep(0f, 1f, _e51);
    let _e53 = smoothed;
    let _e54 = smoothed;
    let _e57 = unnamed.subpixelStrength;
    return ((_e53 * _e54) * _e57);
}

fn Luma_u0028_vf3_u003b(color: ptr<function, vec3<f32>>) -> f32 {
    let _e40 = (*color);
    return dot(_e40, vec3<f32>(0.299f, 0.587f, 0.114f));
}

fn LumaAt_u0028_vf2_u003b(uv: ptr<function, vec2<f32>>) -> f32 {
    var param: vec3<f32>;

    let _e41 = (*uv);
    let _e42 = textureSampleLevel(image, linearSampler, _e41, 0f);
    param = _e42.xyz;
    let _e44 = Luma_u0028_vf3_u003b((&param));
    return _e44;
}

fn LumaOffset_u0028_vf2_u003b_vf2_u003b(uv_1: ptr<function, vec2<f32>>, offset: ptr<function, vec2<f32>>) -> f32 {
    var param_1: vec2<f32>;

    let _e42 = (*uv_1);
    let _e43 = (*offset);
    let _e45 = unnamed.texelSize;
    param_1 = (_e42 + (_e43 * _e45));
    let _e48 = LumaAt_u0028_vf2_u003b((&param_1));
    return _e48;
}

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var uv_2: vec2<f32>;
    var centre: vec4<f32>;
    var lumaCentre_1: f32;
    var param_2: vec3<f32>;
    var lumaNorth: f32;
    var param_3: vec2<f32>;
    var param_4: vec2<f32>;
    var lumaSouth: f32;
    var param_5: vec2<f32>;
    var param_6: vec2<f32>;
    var lumaWest: f32;
    var param_7: vec2<f32>;
    var param_8: vec2<f32>;
    var lumaEast: f32;
    var param_9: vec2<f32>;
    var param_10: vec2<f32>;
    var lumaMax: f32;
    var lumaMin: f32;
    var lumaRange_1: f32;
    var lumaNorthWest: f32;
    var param_11: vec2<f32>;
    var param_12: vec2<f32>;
    var lumaNorthEast: f32;
    var param_13: vec2<f32>;
    var param_14: vec2<f32>;
    var lumaSouthWest: f32;
    var param_15: vec2<f32>;
    var param_16: vec2<f32>;
    var lumaSouthEast: f32;
    var param_17: vec2<f32>;
    var param_18: vec2<f32>;
    var edgeHorizontal: f32;
    var edgeVertical: f32;
    var horizontal: bool;
    var lumaBefore: f32;
    var lumaAfter: f32;
    var gradientBefore: f32;
    var gradientAfter: f32;
    var before: bool;
    var gradient: f32;
    var stepLength: f32;
    var lumaOther: f32;
    var lumaEdge: f32;
    var edgeUv: vec2<f32>;
    var along: vec2<f32>;
    var gradientScaled: f32;
    var uvNegative: vec2<f32>;
    var uvPositive: vec2<f32>;
    var deltaNegative: f32;
    var deltaPositive: f32;
    var doneNegative: bool;
    var donePositive: bool;
    var step_: i32;
    var indexable: array<f32, 10>;
    var param_19: vec2<f32>;
    var indexable_1: array<f32, 10>;
    var param_20: vec2<f32>;
    var distanceNegative: f32;
    var distancePositive: f32;
    var negativeNearer: bool;
    var distanceNearer: f32;
    var edgeLength: f32;
    var centreBelowEdge: bool;
    var endBelowEdge: bool;
    var edgeBlend: f32;
    var neighbourAverage_1: f32;
    var blend: f32;
    var param_21: f32;
    var param_22: f32;
    var param_23: f32;
    var blendUv: vec2<f32>;

    let _e112 = (*input).uv;
    uv_2 = _e112;
    let _e113 = uv_2;
    let _e114 = textureSampleLevel(image, linearSampler, _e113, 0f);
    centre = _e114;
    let _e115 = centre;
    param_2 = _e115.xyz;
    let _e117 = Luma_u0028_vf3_u003b((&param_2));
    lumaCentre_1 = _e117;
    let _e118 = uv_2;
    param_3 = _e118;
    param_4 = vec2<f32>(0f, -1f);
    let _e119 = LumaOffset_u0028_vf2_u003b_vf2_u003b((&param_3), (&param_4));
    lumaNorth = _e119;
    let _e120 = uv_2;
    param_5 = _e120;
    param_6 = vec2<f32>(0f, 1f);
    let _e121 = LumaOffset_u0028_vf2_u003b_vf2_u003b((&param_5), (&param_6));
    lumaSouth = _e121;
    let _e122 = uv_2;
    param_7 = _e122;
    param_8 = vec2<f32>(-1f, 0f);
    let _e123 = LumaOffset_u0028_vf2_u003b_vf2_u003b((&param_7), (&param_8));
    lumaWest = _e123;
    let _e124 = uv_2;
    param_9 = _e124;
    param_10 = vec2<f32>(1f, 0f);
    let _e125 = LumaOffset_u0028_vf2_u003b_vf2_u003b((&param_9), (&param_10));
    lumaEast = _e125;
    let _e126 = lumaCentre_1;
    let _e127 = lumaNorth;
    let _e128 = lumaSouth;
    let _e130 = lumaWest;
    let _e131 = lumaEast;
    lumaMax = max(_e126, max(max(_e127, _e128), max(_e130, _e131)));
    let _e135 = lumaCentre_1;
    let _e136 = lumaNorth;
    let _e137 = lumaSouth;
    let _e139 = lumaWest;
    let _e140 = lumaEast;
    lumaMin = min(_e135, min(min(_e136, _e137), min(_e139, _e140)));
    let _e144 = lumaMax;
    let _e145 = lumaMin;
    lumaRange_1 = (_e144 - _e145);
    let _e147 = lumaRange_1;
    let _e148 = lumaMax;
    if (_e147 < max(0.0312f, (_e148 * 0.125f))) {
        let _e152 = centre;
        return _e152;
    }
    let _e153 = uv_2;
    param_11 = _e153;
    param_12 = vec2<f32>(-1f, -1f);
    let _e154 = LumaOffset_u0028_vf2_u003b_vf2_u003b((&param_11), (&param_12));
    lumaNorthWest = _e154;
    let _e155 = uv_2;
    param_13 = _e155;
    param_14 = vec2<f32>(1f, -1f);
    let _e156 = LumaOffset_u0028_vf2_u003b_vf2_u003b((&param_13), (&param_14));
    lumaNorthEast = _e156;
    let _e157 = uv_2;
    param_15 = _e157;
    param_16 = vec2<f32>(-1f, 1f);
    let _e158 = LumaOffset_u0028_vf2_u003b_vf2_u003b((&param_15), (&param_16));
    lumaSouthWest = _e158;
    let _e159 = uv_2;
    param_17 = _e159;
    param_18 = vec2<f32>(1f, 1f);
    let _e160 = LumaOffset_u0028_vf2_u003b_vf2_u003b((&param_17), (&param_18));
    lumaSouthEast = _e160;
    let _e161 = lumaNorthWest;
    let _e162 = lumaSouthWest;
    let _e164 = lumaWest;
    let _e168 = lumaNorth;
    let _e169 = lumaSouth;
    let _e171 = lumaCentre_1;
    let _e177 = lumaNorthEast;
    let _e178 = lumaSouthEast;
    let _e180 = lumaEast;
    edgeHorizontal = ((abs(((_e161 + _e162) - (2f * _e164))) + (2f * abs(((_e168 + _e169) - (2f * _e171))))) + abs(((_e177 + _e178) - (2f * _e180))));
    let _e185 = lumaNorthWest;
    let _e186 = lumaNorthEast;
    let _e188 = lumaNorth;
    let _e192 = lumaWest;
    let _e193 = lumaEast;
    let _e195 = lumaCentre_1;
    let _e201 = lumaSouthWest;
    let _e202 = lumaSouthEast;
    let _e204 = lumaSouth;
    edgeVertical = ((abs(((_e185 + _e186) - (2f * _e188))) + (2f * abs(((_e192 + _e193) - (2f * _e195))))) + abs(((_e201 + _e202) - (2f * _e204))));
    let _e209 = edgeHorizontal;
    let _e210 = edgeVertical;
    horizontal = (_e209 >= _e210);
    let _e212 = horizontal;
    let _e213 = lumaNorth;
    let _e214 = lumaWest;
    lumaBefore = select(_e214, _e213, _e212);
    let _e216 = horizontal;
    let _e217 = lumaSouth;
    let _e218 = lumaEast;
    lumaAfter = select(_e218, _e217, _e216);
    let _e220 = lumaBefore;
    let _e221 = lumaCentre_1;
    gradientBefore = abs((_e220 - _e221));
    let _e224 = lumaAfter;
    let _e225 = lumaCentre_1;
    gradientAfter = abs((_e224 - _e225));
    let _e228 = gradientBefore;
    let _e229 = gradientAfter;
    before = (_e228 >= _e229);
    let _e231 = gradientBefore;
    let _e232 = gradientAfter;
    gradient = max(_e231, _e232);
    let _e234 = horizontal;
    let _e237 = unnamed.texelSize[1u];
    let _e240 = unnamed.texelSize[0u];
    stepLength = select(_e240, _e237, _e234);
    let _e242 = before;
    let _e243 = lumaBefore;
    let _e244 = lumaAfter;
    lumaOther = select(_e244, _e243, _e242);
    let _e246 = before;
    if _e246 {
        let _e247 = stepLength;
        stepLength = -(_e247);
    }
    let _e249 = lumaCentre_1;
    let _e250 = lumaOther;
    lumaEdge = (0.5f * (_e249 + _e250));
    let _e253 = uv_2;
    edgeUv = _e253;
    let _e254 = horizontal;
    if _e254 {
        let _e255 = stepLength;
        let _e258 = edgeUv[1u];
        edgeUv[1u] = (_e258 + (_e255 * 0.5f));
    } else {
        let _e261 = stepLength;
        let _e264 = edgeUv[0u];
        edgeUv[0u] = (_e264 + (_e261 * 0.5f));
    }
    let _e267 = horizontal;
    let _e270 = unnamed.texelSize[0u];
    let _e274 = unnamed.texelSize[1u];
    along = select(vec2<f32>(0f, _e274), vec2<f32>(_e270, 0f), vec2(_e267));
    let _e278 = gradient;
    gradientScaled = (_e278 * 0.25f);
    let _e280 = edgeUv;
    uvNegative = _e280;
    let _e281 = edgeUv;
    uvPositive = _e281;
    deltaNegative = 0f;
    deltaPositive = 0f;
    doneNegative = false;
    donePositive = false;
    step_ = 0i;
    loop {
        let _e282 = step_;
        if (_e282 < 10i) {
            let _e284 = doneNegative;
            if !(_e284) {
                let _e286 = along;
                let _e287 = step_;
                indexable = array<f32, 10>(1f, 1f, 1f, 1f, 1.5f, 2f, 2f, 2f, 4f, 8f);
                let _e289 = indexable[_e287];
                let _e291 = uvNegative;
                uvNegative = (_e291 - (_e286 * _e289));
                let _e293 = uvNegative;
                param_19 = _e293;
                let _e294 = LumaAt_u0028_vf2_u003b((&param_19));
                let _e295 = lumaEdge;
                deltaNegative = (_e294 - _e295);
                let _e297 = deltaNegative;
                let _e299 = gradientScaled;
                doneNegative = (abs(_e297) >= _e299);
            }
            let _e301 = donePositive;
            if !(_e301) {
                let _e303 = along;
                let _e304 = step_;
                indexable_1 = array<f32, 10>(1f, 1f, 1f, 1f, 1.5f, 2f, 2f, 2f, 4f, 8f);
                let _e306 = indexable_1[_e304];
                let _e308 = uvPositive;
                uvPositive = (_e308 + (_e303 * _e306));
                let _e310 = uvPositive;
                param_20 = _e310;
                let _e311 = LumaAt_u0028_vf2_u003b((&param_20));
                let _e312 = lumaEdge;
                deltaPositive = (_e311 - _e312);
                let _e314 = deltaPositive;
                let _e316 = gradientScaled;
                donePositive = (abs(_e314) >= _e316);
            }
            continue;
        } else {
            break;
        }
        continuing {
            let _e318 = step_;
            step_ = (_e318 + 1i);
        }
    }
    let _e320 = horizontal;
    let _e322 = uv_2[0u];
    let _e324 = uvNegative[0u];
    let _e327 = uv_2[1u];
    let _e329 = uvNegative[1u];
    distanceNegative = select((_e327 - _e329), (_e322 - _e324), _e320);
    let _e332 = horizontal;
    let _e334 = uvPositive[0u];
    let _e336 = uv_2[0u];
    let _e339 = uvPositive[1u];
    let _e341 = uv_2[1u];
    distancePositive = select((_e339 - _e341), (_e334 - _e336), _e332);
    let _e344 = distanceNegative;
    let _e345 = distancePositive;
    negativeNearer = (_e344 < _e345);
    let _e347 = distanceNegative;
    let _e348 = distancePositive;
    distanceNearer = min(_e347, _e348);
    let _e350 = distanceNegative;
    let _e351 = distancePositive;
    edgeLength = (_e350 + _e351);
    let _e353 = lumaCentre_1;
    let _e354 = lumaEdge;
    centreBelowEdge = (_e353 < _e354);
    let _e356 = negativeNearer;
    let _e357 = deltaNegative;
    let _e358 = deltaPositive;
    endBelowEdge = (select(_e358, _e357, _e356) < 0f);
    let _e361 = endBelowEdge;
    let _e362 = centreBelowEdge;
    let _e364 = distanceNearer;
    let _e365 = edgeLength;
    edgeBlend = select(0f, (0.5f - (_e364 / _e365)), (_e361 != _e362));
    let _e369 = lumaNorth;
    let _e370 = lumaSouth;
    let _e372 = lumaWest;
    let _e374 = lumaEast;
    let _e377 = lumaNorthWest;
    let _e379 = lumaNorthEast;
    let _e381 = lumaSouthWest;
    let _e383 = lumaSouthEast;
    neighbourAverage_1 = ((((((2f * (((_e369 + _e370) + _e372) + _e374)) + _e377) + _e379) + _e381) + _e383) / 12f);
    let _e386 = edgeBlend;
    let _e387 = lumaCentre_1;
    param_21 = _e387;
    let _e388 = lumaRange_1;
    param_22 = _e388;
    let _e389 = neighbourAverage_1;
    param_23 = _e389;
    let _e390 = SubpixelBlend_u0028_f1_u003b_f1_u003b_f1_u003b((&param_21), (&param_22), (&param_23));
    blend = max(_e386, _e390);
    let _e392 = uv_2;
    blendUv = _e392;
    let _e393 = horizontal;
    if _e393 {
        let _e394 = blend;
        let _e395 = stepLength;
        let _e398 = blendUv[1u];
        blendUv[1u] = (_e398 + (_e394 * _e395));
    } else {
        let _e401 = blend;
        let _e402 = stepLength;
        let _e405 = blendUv[0u];
        blendUv[0u] = (_e405 + (_e401 * _e402));
    }
    let _e408 = blendUv;
    let _e409 = textureSampleLevel(image, linearSampler, _e408, 0f);
    let _e410 = _e409.xyz;
    let _e412 = centre[3u];
    return vec4<f32>(_e410.x, _e410.y, _e410.z, _e412);
}

fn main_1() {
    var input_1: FSInput;
    var param_24: FSInput;

    let _e41 = input_u002e_pos_1;
    input_1.pos = _e41;
    let _e43 = input_u002e_uv_1;
    input_1.uv = _e43;
    let _e45 = input_1;
    param_24 = _e45;
    let _e46 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf21_u003b((&param_24));
    u0040_entryPointOutput = _e46;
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
