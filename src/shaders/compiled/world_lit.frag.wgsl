diagnostic(off, derivative_uniformity);

struct FSInput {
    pos: vec4<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
    fogFactor: f32,
    eyeDepth: f32,
    worldPosition: vec3<f32>,
    darkening: vec3<f32>,
}

struct SceneLighting {
    sceneLightDirection: vec4<f32>,
    sceneLightColor: vec4<f32>,
    diffuseCurve: vec4<f32>,
    rimParameters: vec4<f32>,
    specularParameters: vec4<f32>,
    sceneFogColor: vec4<f32>,
    sceneFogParameters: vec4<f32>,
    cameraPosition: vec4<f32>,
    sunViewProjection: mat4x4<f32>,
    sunShadowParameters: vec4<f32>,
    lightingParameters: vec4<f32>,
    cloudParameters: vec4<f32>,
    cloudOffset: vec4<f32>,
    skyFill: vec4<f32>,
    sunTowards: vec4<f32>,
    sunColor: vec4<f32>,
}

struct DynamicLights {
    dynamicLightCount: u32,
    dynamicLightWrap: f32,
    dynamicWorldLightCount: u32,
    groundShadowOpacity: f32,
    dynamicLightPositionAndRadius: array<vec4<f32>, 32>,
    dynamicLightColor: array<vec4<f32>, 32>,
    dynamicLightGrid: vec4<f32>,
    dynamicLightGridCells: array<vec4<u32>, 64>,
}

struct FogUniforms {
    fogEnabled: u32,
    alphaDiscardEnabled: u32,
    alphaThreshold: f32,
    alphaToCoverage: u32,
    fogStart: f32,
    fogEnd: f32,
    fogPadding: vec2<f32>,
    fogColor: vec4<f32>,
}

@group(3) @binding(1) 
var<uniform> unnamed: SceneLighting;
@group(3) @binding(2) 
var<uniform> unnamed_1: DynamicLights;
@group(2) @binding(4) 
var sunShadowMap: texture_depth_2d;
@group(2) @binding(5) 
var sunShadowSampler: sampler_comparison;
@group(2) @binding(6) 
var terrainSunLight: texture_2d<f32>;
@group(2) @binding(7) 
var terrainSunSampler: sampler;
@group(2) @binding(0) 
var tex: texture_2d<f32>;
@group(2) @binding(1) 
var s: sampler;
@group(2) @binding(2) 
var groundShadowMask: texture_2d<f32>;
@group(2) @binding(3) 
var groundShadowSampler: sampler;
@group(3) @binding(0) 
var<uniform> unnamed_2: FogUniforms;
var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> input_u002e_color_1: vec4<f32>;
var<private> input_u002e_fogFactor_1: f32;
var<private> input_u002e_eyeDepth_1: f32;
var<private> input_u002e_worldPosition_1: vec3<f32>;
var<private> input_u002e_darkening_1: vec3<f32>;
var<private> u0040_entryPointOutput: vec4<f32>;

fn EnhancedFogAmount_u0028_f1_u003b(eyeDepth: ptr<function, f32>) -> f32 {
    var scaledDistance: f32;

    let _e132 = (*eyeDepth);
    let _e135 = unnamed.sceneFogParameters[0u];
    let _e140 = unnamed.sceneFogParameters[2u];
    scaledDistance = (max((_e132 - _e135), 0f) * _e140);
    let _e142 = scaledDistance;
    let _e144 = scaledDistance;
    return clamp((1f - exp((-(_e142) * _e144))), 0f, 1f);
}

fn DrawFogColor_u0028_() -> vec3<f32> {
    let _e131 = unnamed.sceneFogColor;
    return _e131.xyz;
}

fn DrawColor_u0028_vf3_u003b(color: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e131 = (*color);
    return _e131;
}

fn TexelColor_u0028_vf3_u003b(texel: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e131 = (*texel);
    return _e131;
}

fn KeepsLightAboveOne_u0028_() -> bool {
    return false;
}

fn PointLightFalloff_u0028_vf3_u003b_f1_u003b(toLight: ptr<function, vec3<f32>>, radius: ptr<function, f32>) -> f32 {
    var horizontal: f32;

    let _e133 = (*toLight);
    horizontal = length(_e133.xy);
    let _e136 = horizontal;
    let _e137 = (*radius);
    let _e139 = (*radius);
    let _e140 = horizontal;
    let _e142 = (*radius);
    return select(0f, ((_e139 - _e140) / _e142), (_e136 < _e137));
}

fn FirstLights_u0028_u1_u003b(count: ptr<function, u32>) -> u32 {
    let _e131 = (*count);
    let _e133 = (*count);
    return select(((1u << bitcast<u32>(_e133)) - 1u), 4294967295u, (_e131 >= 32u));
}

fn DynamicLightsAt_u0028_vf3_u003b(worldPosition: ptr<function, vec3<f32>>) -> u32 {
    var cell: vec2<f32>;
    var index: u32;

    let _e133 = (*worldPosition);
    let _e136 = unnamed_1.dynamicLightGrid;
    let _e140 = unnamed_1.dynamicLightGrid;
    cell = floor(((_e133.xy - _e136.xy) * _e140.zw));
    let _e144 = cell;
    let _e147 = cell;
    if (any((_e144 < vec2<f32>(0f, 0f))) || any((_e147 >= vec2<f32>(16f, 16f)))) {
        return 0u;
    }
    let _e152 = cell[1u];
    let _e156 = cell[0u];
    index = ((u32(_e152) * 16u) + u32(_e156));
    let _e159 = index;
    let _e162 = index;
    let _e167 = unnamed_1.dynamicLightGridCells[(_e159 >> bitcast<u32>(2u))][(_e162 & 3u)];
    return _e167;
}

fn WorldDynamicLighting_u0028_vf3_u003b(worldPosition_1: ptr<function, vec3<f32>>) -> vec3<f32> {
    var light: vec3<f32>;
    var lights: u32;
    var param: vec3<f32>;
    var param_1: u32;
    var i: u32;
    var positionAndRadius: vec4<f32>;
    var param_2: vec3<f32>;
    var param_3: f32;

    light = vec3<f32>(0f, 0f, 0f);
    let _e139 = (*worldPosition_1);
    param = _e139;
    let _e140 = DynamicLightsAt_u0028_vf3_u003b((&param));
    let _e142 = unnamed_1.dynamicWorldLightCount;
    let _e144 = unnamed_1.dynamicLightCount;
    param_1 = min(_e142, _e144);
    let _e146 = FirstLights_u0028_u1_u003b((&param_1));
    lights = (_e140 & _e146);
    loop {
        let _e148 = lights;
        if (_e148 != 0u) {
            let _e150 = lights;
            i = firstTrailingBit(_e150);
            let _e152 = lights;
            let _e154 = lights;
            lights = (_e154 & (_e152 - 1u));
            let _e156 = i;
            let _e159 = unnamed_1.dynamicLightPositionAndRadius[_e156];
            positionAndRadius = _e159;
            let _e160 = i;
            let _e163 = unnamed_1.dynamicLightColor[_e160];
            let _e165 = positionAndRadius;
            let _e167 = (*worldPosition_1);
            param_2 = (_e165.xyz - _e167);
            let _e170 = positionAndRadius[3u];
            param_3 = _e170;
            let _e171 = PointLightFalloff_u0028_vf3_u003b_f1_u003b((&param_2), (&param_3));
            let _e173 = light;
            light = (_e173 + (_e163.xyz * _e171));
            continue;
        } else {
            break;
        }
    }
    let _e175 = light;
    return _e175;
}

fn PaintedColor_u0028_vf3_u003b(color_1: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e131 = (*color_1);
    return _e131;
}

fn GroundLight_u0028_vf3_u003b_f1_u003b_f1_u003b_f1_u003b_vf2_u003b(stored: ptr<function, vec3<f32>>, sunShadow: ptr<function, f32>, sunVisible: ptr<function, f32>, cloud: ptr<function, f32>, worldPosition_2: ptr<function, vec2<f32>>) -> vec3<f32> {
    var painted: vec3<f32>;
    var param_4: vec3<f32>;
    var ground: vec3<f32>;
    var cellUv: vec2<f32>;
    var direct: vec3<f32>;
    var covered: vec3<f32>;
    var param_5: vec3<f32>;

    let _e142 = (*stored);
    param_4 = _e142;
    let _e143 = PaintedColor_u0028_vf3_u003b((&param_4));
    painted = _e143;
    let _e144 = painted;
    let _e145 = (*sunShadow);
    ground = (_e144 * _e145);
    let _e147 = (*cloud);
    let _e151 = unnamed.lightingParameters[1u];
    if ((_e147 < 1f) && (_e151 > 0f)) {
        let _e154 = (*worldPosition_2);
        cellUv = (((_e154 / vec2(100f)) + vec2(0.5f)) / vec2(256f));
        let _e161 = cellUv;
        let _e162 = textureSampleLevel(terrainSunLight, terrainSunSampler, _e161, 0f);
        direct = _e162.xyz;
        let _e164 = painted;
        let _e165 = (*stored);
        let _e166 = direct;
        let _e167 = (*sunVisible);
        let _e169 = (*cloud);
        param_5 = max((_e165 - ((_e166 * _e167) * (1f - _e169))), vec3<f32>(0f, 0f, 0f));
        let _e174 = PaintedColor_u0028_vf3_u003b((&param_5));
        covered = (_e164 - _e174);
        let _e176 = ground;
        let _e177 = covered;
        ground = max((_e176 - _e177), vec3<f32>(0f, 0f, 0f));
    }
    let _e180 = ground;
    return _e180;
}

fn CloudHash_u0028_vf2_u003b(p: ptr<function, vec2<f32>>) -> f32 {
    let _e131 = (*p);
    return fract((sin(dot(_e131, vec2<f32>(127.1f, 311.7f))) * 43758.547f));
}

fn CloudNoise_u0028_vf2_u003b(p_1: ptr<function, vec2<f32>>) -> f32 {
    var cell_1: vec2<f32>;
    var f: vec2<f32>;
    var u: vec2<f32>;
    var a: f32;
    var param_6: vec2<f32>;
    var b: f32;
    var param_7: vec2<f32>;
    var c: f32;
    var param_8: vec2<f32>;
    var d: f32;
    var param_9: vec2<f32>;

    let _e142 = (*p_1);
    cell_1 = floor(_e142);
    let _e144 = (*p_1);
    f = fract(_e144);
    let _e146 = f;
    let _e147 = f;
    let _e149 = f;
    u = ((_e146 * _e147) * (vec2(3f) - (_e149 * 2f)));
    let _e154 = cell_1;
    param_6 = _e154;
    let _e155 = CloudHash_u0028_vf2_u003b((&param_6));
    a = _e155;
    let _e156 = cell_1;
    param_7 = (_e156 + vec2<f32>(1f, 0f));
    let _e158 = CloudHash_u0028_vf2_u003b((&param_7));
    b = _e158;
    let _e159 = cell_1;
    param_8 = (_e159 + vec2<f32>(0f, 1f));
    let _e161 = CloudHash_u0028_vf2_u003b((&param_8));
    c = _e161;
    let _e162 = cell_1;
    param_9 = (_e162 + vec2<f32>(1f, 1f));
    let _e164 = CloudHash_u0028_vf2_u003b((&param_9));
    d = _e164;
    let _e165 = a;
    let _e166 = b;
    let _e168 = u[0u];
    let _e170 = c;
    let _e171 = d;
    let _e173 = u[0u];
    let _e176 = u[1u];
    return mix(mix(_e165, _e166, _e168), mix(_e170, _e171, _e173), _e176);
}

fn CloudLight_u0028_vf2_u003b_vf4_u003b_vf2_u003b(xy: ptr<function, vec2<f32>>, parameters: ptr<function, vec4<f32>>, offset: ptr<function, vec2<f32>>) -> f32 {
    var p_2: vec2<f32>;
    var cover: f32;
    var param_10: vec2<f32>;
    var param_11: vec2<f32>;
    var param_12: vec2<f32>;
    var threshold: f32;
    var cloud_1: f32;

    let _e141 = (*parameters)[0u];
    if (_e141 <= 0f) {
        return 1f;
    }
    let _e143 = (*xy);
    let _e144 = (*offset);
    let _e147 = (*parameters)[1u];
    p_2 = ((_e143 + _e144) * _e147);
    let _e149 = p_2;
    param_10 = _e149;
    let _e150 = CloudNoise_u0028_vf2_u003b((&param_10));
    let _e152 = p_2;
    param_11 = ((_e152 * 2.03f) + vec2(17.1f));
    let _e156 = CloudNoise_u0028_vf2_u003b((&param_11));
    let _e159 = p_2;
    param_12 = ((_e159 * 4.07f) + vec2(31.7f));
    let _e163 = CloudNoise_u0028_vf2_u003b((&param_12));
    cover = (((0.55f * _e150) + (0.3f * _e156)) + (0.15f * _e163));
    let _e167 = (*parameters)[2u];
    threshold = (1f - _e167);
    let _e169 = threshold;
    let _e171 = threshold;
    let _e173 = cover;
    cloud_1 = smoothstep((_e169 - 0.12f), (_e171 + 0.12f), _e173);
    let _e176 = (*parameters)[0u];
    let _e177 = cloud_1;
    return (1f - (_e176 * _e177));
}

fn SunVisibility_u0028_vf3_u003b_vf3_u003b(worldPosition_3: ptr<function, vec3<f32>>, worldNormal: ptr<function, vec3<f32>>) -> f32 {
    var slope: f32;
    var lifted: vec3<f32>;
    var clip: vec4<f32>;
    var ndc: vec3<f32>;
    var uv: vec2<f32>;
    var turn: f32;
    var rotation: mat2x2<f32>;
    var radius_1: f32;
    var visible: f32;
    var i_1: i32;
    var offset_1: vec2<f32>;
    var indexable: array<vec2<f32>, 12>;
    var indexable_1: array<f32, 12>;

    let _e147 = unnamed.sunShadowParameters[0u];
    if (_e147 <= 0f) {
        return 1f;
    }
    let _e149 = (*worldNormal);
    let _e151 = unnamed.sunTowards;
    slope = (1f - clamp(dot(_e149, _e151.xyz), 0f, 1f));
    let _e156 = (*worldPosition_3);
    let _e157 = (*worldNormal);
    let _e158 = slope;
    let _e163 = unnamed.sunShadowParameters[3u];
    lifted = (_e156 + (_e157 * ((1.5f + (2f * _e158)) * _e163)));
    let _e167 = lifted;
    let _e173 = unnamed.sunViewProjection;
    clip = (vec4<f32>(_e167.x, _e167.y, _e167.z, 1f) * transpose(_e173));
    let _e176 = clip;
    let _e179 = clip[3u];
    ndc = (_e176.xyz / vec3(_e179));
    let _e183 = ndc[0u];
    let _e187 = ndc[1u];
    uv = vec2<f32>(((_e183 * 0.5f) + 0.5f), (0.5f - (_e187 * 0.5f)));
    let _e191 = uv;
    let _e194 = uv;
    let _e199 = ndc[2u];
    if ((any((_e191 < vec2<f32>(0f, 0f))) || any((_e194 > vec2<f32>(1f, 1f)))) || (_e199 >= 1f)) {
        return 1f;
    }
    let _e202 = (*worldPosition_3);
    turn = (6.2831855f * fract((52.982918f * fract(dot(_e202.xy, vec2<f32>(0.06711056f, 0.00583715f))))));
    let _e209 = turn;
    let _e211 = turn;
    let _e214 = turn;
    let _e216 = turn;
    rotation = mat2x2<f32>(vec2<f32>(cos(_e209), -(sin(_e211))), vec2<f32>(sin(_e214), cos(_e216)));
    let _e223 = unnamed.sunShadowParameters[2u];
    let _e226 = unnamed.sunShadowParameters[1u];
    radius_1 = ((_e223 * max(_e226, 0.25f)) * 1.5f);
    visible = 0f;
    i_1 = 0i;
    loop {
        let _e230 = i_1;
        if (_e230 < 12i) {
            let _e232 = i_1;
            indexable = array<vec2<f32>, 12>(vec2<f32>(-0.326f, -0.406f), vec2<f32>(-0.84f, -0.074f), vec2<f32>(-0.696f, 0.457f), vec2<f32>(-0.203f, 0.621f), vec2<f32>(0.962f, -0.195f), vec2<f32>(0.473f, -0.48f), vec2<f32>(0.519f, 0.767f), vec2<f32>(0.185f, -0.893f), vec2<f32>(0.507f, 0.064f), vec2<f32>(0.896f, 0.412f), vec2<f32>(-0.322f, -0.933f), vec2<f32>(-0.792f, -0.598f));
            let _e234 = indexable[_e232];
            let _e235 = rotation;
            offset_1 = (_e234 * _e235);
            let _e237 = i_1;
            indexable_1 = array<f32, 12>(0.1692835f, 0.070221f, 0.0727675f, 0.1239773f, 0.0423878f, 0.1173946f, 0.0523786f, 0.0551717f, 0.1726919f, 0.0416241f, 0.04149f, 0.040612f);
            let _e239 = indexable_1[_e237];
            let _e240 = uv;
            let _e241 = offset_1;
            let _e242 = radius_1;
            let _e244 = (_e240 + (_e241 * _e242));
            let _e246 = ndc[2u];
            let _e249 = vec3<f32>(_e244.x, _e244.y, _e246);
            let _e252 = textureSampleCompareLevel(sunShadowMap, sunShadowSampler, _e249.xy, _e249.z);
            let _e254 = visible;
            visible = (_e254 + (_e239 * _e252));
            continue;
        } else {
            break;
        }
        continuing {
            let _e256 = i_1;
            i_1 = (_e256 + 1i);
        }
    }
    let _e258 = visible;
    return _e258;
}

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf2_u002d_vf4_u002d_f1_u002d_f1_u002d_vf3_u002d_vf31_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var texel_1: vec4<f32>;
    var sizeQueryTemp: vec2<u32>;
    var maskWidth: u32;
    var maskHeight: u32;
    var visibility: vec2<f32>;
    var shadow: vec2<f32>;
    var sunVisible_1: f32;
    var cloud_2: f32;
    var param_13: vec3<f32>;
    var param_14: vec3<f32>;
    var param_15: vec2<f32>;
    var param_16: vec4<f32>;
    var param_17: vec2<f32>;
    var ground_1: vec3<f32>;
    var param_18: vec3<f32>;
    var param_19: f32;
    var param_20: f32;
    var param_21: f32;
    var param_22: vec2<f32>;
    var skyShade: vec3<f32>;
    var pointLight: vec3<f32>;
    var param_23: vec3<f32>;
    var summed: vec3<f32>;
    var light_1: vec3<f32>;
    var color_2: vec4<f32>;
    var param_24: vec3<f32>;
    var param_25: vec3<f32>;
    var edge: f32;
    var param_26: f32;

    let _e161 = (*input).uv;
    let _e162 = textureSample(tex, s, _e161);
    texel_1 = _e162;
    let _e163 = textureDimensions(groundShadowMask, 0i);
    sizeQueryTemp = _e163;
    let _e165 = sizeQueryTemp[0u];
    maskWidth = _e165;
    let _e167 = sizeQueryTemp[1u];
    maskHeight = _e167;
    let _e169 = (*input).pos;
    let _e171 = maskWidth;
    let _e173 = maskHeight;
    let _e177 = textureSample(groundShadowMask, groundShadowSampler, (_e169.xy / vec2<f32>(f32(_e171), f32(_e173))));
    visibility = _e177.xy;
    let _e180 = unnamed_1.groundShadowOpacity;
    let _e181 = visibility;
    shadow = (vec2(1f) - ((vec2(1f) - _e181) * _e180));
    sunVisible_1 = 1f;
    cloud_2 = 1f;
    let _e189 = unnamed.sunShadowParameters[0u];
    if (_e189 > 0f) {
        let _e192 = (*input).worldPosition;
        param_13 = _e192;
        param_14 = vec3<f32>(0f, 0f, 1f);
        let _e193 = SunVisibility_u0028_vf3_u003b_vf3_u003b((&param_13), (&param_14));
        sunVisible_1 = _e193;
        let _e195 = (*input).worldPosition;
        param_15 = _e195.xy;
        let _e198 = unnamed.cloudParameters;
        param_16 = _e198;
        let _e200 = unnamed.cloudOffset;
        param_17 = _e200.xy;
        let _e202 = CloudLight_u0028_vf2_u003b_vf4_u003b_vf2_u003b((&param_15), (&param_16), (&param_17));
        cloud_2 = _e202;
    }
    let _e205 = unnamed.sunShadowParameters[0u];
    let _e206 = sunVisible_1;
    let _e211 = shadow[0u];
    shadow[0u] = (_e211 * (1f - (_e205 * (1f - _e206))));
    let _e215 = (*input).color;
    param_18 = _e215.xyz;
    let _e218 = shadow[0u];
    param_19 = _e218;
    let _e219 = sunVisible_1;
    param_20 = _e219;
    let _e220 = cloud_2;
    param_21 = _e220;
    let _e222 = (*input).worldPosition;
    param_22 = _e222.xy;
    let _e224 = GroundLight_u0028_vf3_u003b_f1_u003b_f1_u003b_f1_u003b_vf2_u003b((&param_18), (&param_19), (&param_20), (&param_21), (&param_22));
    ground_1 = _e224;
    let _e226 = unnamed.skyFill;
    let _e230 = unnamed.skyFill[3u];
    let _e231 = sunVisible_1;
    let _e232 = cloud_2;
    skyShade = mix(vec3<f32>(1f, 1f, 1f), _e226.xyz, vec3((_e230 * (1f - (_e231 * _e232)))));
    let _e239 = (*input).worldPosition;
    param_23 = _e239;
    let _e240 = WorldDynamicLighting_u0028_vf3_u003b((&param_23));
    let _e242 = shadow[1u];
    let _e245 = (*input).darkening;
    pointLight = max(((_e240 * _e242) + _e245), vec3<f32>(0f, 0f, 0f));
    let _e248 = ground_1;
    let _e249 = skyShade;
    let _e251 = pointLight;
    summed = ((_e248 * _e249) + _e251);
    let _e253 = KeepsLightAboveOne_u0028_();
    let _e254 = summed;
    let _e255 = summed;
    light_1 = select(clamp(_e255, vec3(0f), vec3(1f)), _e254, vec3(_e253));
    let _e261 = texel_1;
    param_24 = _e261.xyz;
    let _e263 = TexelColor_u0028_vf3_u003b((&param_24));
    let _e264 = light_1;
    param_25 = (_e263 * _e264);
    let _e266 = DrawColor_u0028_vf3_u003b((&param_25));
    let _e268 = texel_1[3u];
    let _e271 = (*input).color[3u];
    color_2 = vec4<f32>(_e266.x, _e266.y, _e266.z, (_e268 * _e271));
    let _e278 = unnamed_2.alphaToCoverage;
    if (_e278 != 0u) {
        let _e281 = color_2[3u];
        let _e283 = unnamed_2.alphaThreshold;
        let _e286 = color_2[3u];
        let _e287 = fwidth(_e286);
        edge = clamp((((_e281 - _e283) / max(_e287, 0.0001f)) + 0.5f), 0f, 1f);
        let _e292 = edge;
        let _e294 = color_2[3u];
        color_2[3u] = (_e294 * _e292);
        let _e298 = color_2[3u];
        if (_e298 <= 0f) {
            discard;
        }
    } else {
        let _e301 = unnamed_2.alphaDiscardEnabled;
        let _e304 = color_2[3u];
        let _e306 = unnamed_2.alphaThreshold;
        if ((_e301 != 0u) && (_e304 <= _e306)) {
            discard;
        }
    }
    let _e310 = unnamed_2.fogEnabled;
    let _e314 = unnamed.sceneFogColor[3u];
    if ((_e310 != 0u) && (_e314 > 0f)) {
        let _e317 = color_2;
        let _e319 = DrawFogColor_u0028_();
        let _e321 = (*input).eyeDepth;
        param_26 = _e321;
        let _e322 = EnhancedFogAmount_u0028_f1_u003b((&param_26));
        let _e324 = mix(_e317.xyz, _e319, vec3(_e322));
        color_2[0u] = _e324.x;
        color_2[1u] = _e324.y;
        color_2[2u] = _e324.z;
    }
    let _e331 = color_2;
    return _e331;
}

fn main_1() {
    var input_1: FSInput;
    var param_27: FSInput;

    let _e132 = input_u002e_pos_1;
    input_1.pos = _e132;
    let _e134 = input_u002e_uv_1;
    input_1.uv = _e134;
    let _e136 = input_u002e_color_1;
    input_1.color = _e136;
    let _e138 = input_u002e_fogFactor_1;
    input_1.fogFactor = _e138;
    let _e140 = input_u002e_eyeDepth_1;
    input_1.eyeDepth = _e140;
    let _e142 = input_u002e_worldPosition_1;
    input_1.worldPosition = _e142;
    let _e144 = input_u002e_darkening_1;
    input_1.darkening = _e144;
    let _e146 = input_1;
    param_27 = _e146;
    let _e147 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf2_u002d_vf4_u002d_f1_u002d_f1_u002d_vf3_u002d_vf31_u003b((&param_27));
    u0040_entryPointOutput = _e147;
    return;
}

@fragment 
fn main(@builtin(position) input_u002e_pos: vec4<f32>, @location(0) input_u002e_uv: vec2<f32>, @location(1) input_u002e_color: vec4<f32>, @location(2) input_u002e_fogFactor: f32, @location(3) input_u002e_eyeDepth: f32, @location(4) input_u002e_worldPosition: vec3<f32>, @location(5) input_u002e_darkening: vec3<f32>) -> @location(0) vec4<f32> {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_uv_1 = input_u002e_uv;
    input_u002e_color_1 = input_u002e_color;
    input_u002e_fogFactor_1 = input_u002e_fogFactor;
    input_u002e_eyeDepth_1 = input_u002e_eyeDepth;
    input_u002e_worldPosition_1 = input_u002e_worldPosition;
    input_u002e_darkening_1 = input_u002e_darkening;
    main_1();
    let _e15 = u0040_entryPointOutput;
    return _e15;
}
