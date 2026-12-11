diagnostic(off, derivative_uniformity);

struct Surface {
    albedo: vec3<f32>,
    objectLight: vec3<f32>,
    diffuse: vec3<f32>,
    rim: vec3<f32>,
    normal: vec3<f32>,
    view: vec3<f32>,
    light: vec3<f32>,
    lightDot: f32,
    sunLight: f32,
    worldPosition: vec3<f32>,
    worldNormal: vec3<f32>,
    inWorld: bool,
    material: vec4<f32>,
}

struct FSInput {
    pos: vec4<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
    fogFactor: f32,
    eyeDepth: f32,
    normal: vec3<f32>,
    viewVector: vec3<f32>,
    lightDirection: vec3<f32>,
    worldPositionAndDynamicLights: vec4<f32>,
    worldNormal: vec3<f32>,
    tangent: vec4<f32>,
    worldTangentAndNormalMapScale: vec4<f32>,
    surfaceMaterial: vec4<f32>,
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
@group(2) @binding(0) 
var tex: texture_2d<f32>;
@group(2) @binding(1) 
var s: sampler;
@group(2) @binding(2) 
var normalMap: texture_2d<f32>;
@group(2) @binding(3) 
var normalSampler: sampler;
@group(3) @binding(0) 
var<uniform> unnamed_2: FogUniforms;
var<private> input_u002e_pos_1: vec4<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> input_u002e_color_1: vec4<f32>;
var<private> input_u002e_fogFactor_1: f32;
var<private> input_u002e_eyeDepth_1: f32;
var<private> input_u002e_normal_1: vec3<f32>;
var<private> input_u002e_viewVector_1: vec3<f32>;
var<private> input_u002e_lightDirection_1: vec3<f32>;
var<private> input_u002e_worldPositionAndDynamicLights_1: vec4<f32>;
var<private> input_u002e_worldNormal_1: vec3<f32>;
var<private> input_u002e_tangent_1: vec4<f32>;
var<private> input_u002e_worldTangentAndNormalMapScale_1: vec4<f32>;
var<private> input_u002e_surfaceMaterial_1: vec4<f32>;
var<private> u0040_entryPointOutput: vec4<f32>;

fn EnhancedFogAmount_u0028_f1_u003b(eyeDepth: ptr<function, f32>) -> f32 {
    var scaledDistance: f32;

    let _e138 = (*eyeDepth);
    let _e141 = unnamed.sceneFogParameters[0u];
    let _e146 = unnamed.sceneFogParameters[2u];
    scaledDistance = (max((_e138 - _e141), 0f) * _e146);
    let _e148 = scaledDistance;
    let _e150 = scaledDistance;
    return clamp((1f - exp((-(_e148) * _e150))), 0f, 1f);
}

fn DrawFogColor_u0028_() -> vec3<f32> {
    let _e137 = unnamed.sceneFogColor;
    return _e137.xyz;
}

fn DrawColor_u0028_vf3_u003b(color: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e137 = (*color);
    return _e137;
}

fn SafeNormalize_u0028_vf3_u003b(value: ptr<function, vec3<f32>>) -> vec3<f32> {
    var lengthSquared: f32;

    let _e138 = (*value);
    let _e139 = (*value);
    lengthSquared = dot(_e138, _e139);
    let _e141 = lengthSquared;
    let _e143 = (*value);
    let _e144 = lengthSquared;
    return select(vec3<f32>(0f, 0f, 0f), (_e143 * inverseSqrt(_e144)), vec3((_e141 > 0.000000000001f)));
}

fn ShadeSurface_u0028_struct_u002d_Surface_u002d_vf3_u002d_vf3_u002d_vf3_u002d_vf3_u002d_vf3_u002d_vf3_u002d_vf3_u002d_f1_u002d_f1_u002d_vf3_u002d_vf3_u002d_b1_u002d_vf41_u003b(surface: ptr<function, Surface>) -> vec3<f32> {
    var specularStrength: f32;
    var specular: vec3<f32>;
    var halfVector: vec3<f32>;
    var param: vec3<f32>;
    var param_1: vec3<f32>;
    var highlight: f32;

    let _e145 = (*surface).material[0u];
    let _e148 = unnamed.specularParameters[0u];
    specularStrength = (_e145 * _e148);
    specular = vec3<f32>(0f, 0f, 0f);
    let _e150 = specularStrength;
    let _e153 = (*surface).lightDot;
    if ((_e150 > 0f) && (_e153 > 0f)) {
        let _e157 = (*surface).light;
        param = _e157;
        let _e158 = SafeNormalize_u0028_vf3_u003b((&param));
        let _e160 = (*surface).view;
        param_1 = (_e158 + _e160);
        let _e162 = SafeNormalize_u0028_vf3_u003b((&param_1));
        halfVector = _e162;
        let _e164 = (*surface).normal;
        let _e165 = halfVector;
        let _e170 = unnamed.specularParameters[1u];
        highlight = pow(clamp(dot(_e164, _e165), 0f, 1f), _e170);
        let _e172 = specularStrength;
        let _e173 = highlight;
        let _e176 = (*surface).sunLight;
        let _e179 = unnamed.sceneLightColor;
        let _e183 = (*surface).objectLight;
        specular = ((_e179.xyz * ((_e172 * _e173) * _e176)) * _e183);
    }
    let _e186 = (*surface).albedo;
    let _e188 = (*surface).diffuse;
    let _e191 = (*surface).rim;
    let _e193 = specular;
    return (((_e186 * _e188) + _e191) + _e193);
}

fn RollOffChannel_u0028_f1_u003b_f1_u003b(value_1: ptr<function, f32>, knee: ptr<function, f32>) -> f32 {
    var range: f32;

    let _e139 = (*knee);
    range = (1f - _e139);
    let _e141 = (*value_1);
    let _e142 = (*knee);
    let _e144 = (*knee);
    let _e145 = range;
    let _e146 = (*value_1);
    let _e147 = (*knee);
    let _e151 = range;
    let _e157 = (*value_1);
    return select(_e157, (_e144 + (_e145 * (1f - exp((-(max((_e146 - _e147), 0f)) / _e151))))), (_e141 > _e142));
}

fn RollOffHighlight_u0028_vf3_u003b_f1_u003b(color_1: ptr<function, vec3<f32>>, knee_1: ptr<function, f32>) -> vec3<f32> {
    var param_2: f32;
    var param_3: f32;
    var param_4: f32;
    var param_5: f32;
    var param_6: f32;
    var param_7: f32;

    let _e145 = (*color_1)[0u];
    param_2 = _e145;
    let _e146 = (*knee_1);
    param_3 = _e146;
    let _e147 = RollOffChannel_u0028_f1_u003b_f1_u003b((&param_2), (&param_3));
    let _e149 = (*color_1)[1u];
    param_4 = _e149;
    let _e150 = (*knee_1);
    param_5 = _e150;
    let _e151 = RollOffChannel_u0028_f1_u003b_f1_u003b((&param_4), (&param_5));
    let _e153 = (*color_1)[2u];
    param_6 = _e153;
    let _e154 = (*knee_1);
    param_7 = _e154;
    let _e155 = RollOffChannel_u0028_f1_u003b_f1_u003b((&param_6), (&param_7));
    return clamp(vec3<f32>(_e147, _e151, _e155), vec3(0f), vec3(1f));
}

fn RollsOffHighlight_u0028_f1_u003b(knee_2: ptr<function, f32>) -> bool {
    let _e137 = (*knee_2);
    let _e139 = (*knee_2);
    return ((_e137 > 0f) && (_e139 < 1f));
}

fn KeepsLightAboveOne_u0028_() -> bool {
    return false;
}

fn PointLightFalloff_u0028_vf3_u003b_f1_u003b(toLight: ptr<function, vec3<f32>>, radius: ptr<function, f32>) -> f32 {
    var horizontal: f32;

    let _e139 = (*toLight);
    horizontal = length(_e139.xy);
    let _e142 = horizontal;
    let _e143 = (*radius);
    let _e145 = (*radius);
    let _e146 = horizontal;
    let _e148 = (*radius);
    return select(0f, ((_e145 - _e146) / _e148), (_e142 < _e143));
}

fn FirstLights_u0028_u1_u003b(count: ptr<function, u32>) -> u32 {
    let _e137 = (*count);
    let _e139 = (*count);
    return select(((1u << bitcast<u32>(_e139)) - 1u), 4294967295u, (_e137 >= 32u));
}

fn DynamicLightsAt_u0028_vf3_u003b(worldPosition: ptr<function, vec3<f32>>) -> u32 {
    var cell: vec2<f32>;
    var index: u32;

    let _e139 = (*worldPosition);
    let _e142 = unnamed_1.dynamicLightGrid;
    let _e146 = unnamed_1.dynamicLightGrid;
    cell = floor(((_e139.xy - _e142.xy) * _e146.zw));
    let _e150 = cell;
    let _e153 = cell;
    if (any((_e150 < vec2<f32>(0f, 0f))) || any((_e153 >= vec2<f32>(16f, 16f)))) {
        return 0u;
    }
    let _e158 = cell[1u];
    let _e162 = cell[0u];
    index = ((u32(_e158) * 16u) + u32(_e162));
    let _e165 = index;
    let _e168 = index;
    let _e173 = unnamed_1.dynamicLightGridCells[(_e165 >> bitcast<u32>(2u))][(_e168 & 3u)];
    return _e173;
}

fn DynamicLighting_u0028_vf3_u003b_vf3_u003b(worldPosition_1: ptr<function, vec3<f32>>, worldNormal: ptr<function, vec3<f32>>) -> vec3<f32> {
    var light: vec3<f32>;
    var lights: u32;
    var param_8: vec3<f32>;
    var param_9: u32;
    var i: u32;
    var positionAndRadius: vec4<f32>;
    var toLight_1: vec3<f32>;
    var falloff: f32;
    var param_10: vec3<f32>;
    var param_11: f32;
    var wrapped: f32;
    var param_12: vec3<f32>;

    light = vec3<f32>(0f, 0f, 0f);
    let _e150 = (*worldPosition_1);
    param_8 = _e150;
    let _e151 = DynamicLightsAt_u0028_vf3_u003b((&param_8));
    let _e153 = unnamed_1.dynamicLightCount;
    param_9 = _e153;
    let _e154 = FirstLights_u0028_u1_u003b((&param_9));
    lights = (_e151 & _e154);
    loop {
        let _e156 = lights;
        if (_e156 != 0u) {
            let _e158 = lights;
            i = firstTrailingBit(_e158);
            let _e160 = lights;
            let _e162 = lights;
            lights = (_e162 & (_e160 - 1u));
            let _e164 = i;
            let _e167 = unnamed_1.dynamicLightPositionAndRadius[_e164];
            positionAndRadius = _e167;
            let _e168 = positionAndRadius;
            let _e170 = (*worldPosition_1);
            toLight_1 = (_e168.xyz - _e170);
            let _e172 = toLight_1;
            param_10 = _e172;
            let _e174 = positionAndRadius[3u];
            param_11 = _e174;
            let _e175 = PointLightFalloff_u0028_vf3_u003b_f1_u003b((&param_10), (&param_11));
            falloff = _e175;
            let _e176 = falloff;
            if (_e176 <= 0f) {
                continue;
            }
            let _e178 = (*worldNormal);
            let _e179 = toLight_1;
            param_12 = _e179;
            let _e180 = SafeNormalize_u0028_vf3_u003b((&param_12));
            let _e183 = unnamed_1.dynamicLightWrap;
            let _e187 = unnamed_1.dynamicLightWrap;
            wrapped = clamp(((dot(_e178, _e180) * (1f - _e183)) + _e187), 0f, 1f);
            let _e190 = i;
            let _e193 = unnamed_1.dynamicLightColor[_e190];
            let _e195 = falloff;
            let _e196 = wrapped;
            let _e199 = light;
            light = (_e199 + (_e193.xyz * (_e195 * _e196)));
            continue;
        } else {
            break;
        }
    }
    let _e201 = light;
    return _e201;
}

fn SurfaceReadsDiffuse_u0028_() -> bool {
    return true;
}

fn CloudHash_u0028_vf2_u003b(p: ptr<function, vec2<f32>>) -> f32 {
    let _e137 = (*p);
    return fract((sin(dot(_e137, vec2<f32>(127.1f, 311.7f))) * 43758.547f));
}

fn CloudNoise_u0028_vf2_u003b(p_1: ptr<function, vec2<f32>>) -> f32 {
    var cell_1: vec2<f32>;
    var f: vec2<f32>;
    var u: vec2<f32>;
    var a: f32;
    var param_13: vec2<f32>;
    var b: f32;
    var param_14: vec2<f32>;
    var c: f32;
    var param_15: vec2<f32>;
    var d: f32;
    var param_16: vec2<f32>;

    let _e148 = (*p_1);
    cell_1 = floor(_e148);
    let _e150 = (*p_1);
    f = fract(_e150);
    let _e152 = f;
    let _e153 = f;
    let _e155 = f;
    u = ((_e152 * _e153) * (vec2(3f) - (_e155 * 2f)));
    let _e160 = cell_1;
    param_13 = _e160;
    let _e161 = CloudHash_u0028_vf2_u003b((&param_13));
    a = _e161;
    let _e162 = cell_1;
    param_14 = (_e162 + vec2<f32>(1f, 0f));
    let _e164 = CloudHash_u0028_vf2_u003b((&param_14));
    b = _e164;
    let _e165 = cell_1;
    param_15 = (_e165 + vec2<f32>(0f, 1f));
    let _e167 = CloudHash_u0028_vf2_u003b((&param_15));
    c = _e167;
    let _e168 = cell_1;
    param_16 = (_e168 + vec2<f32>(1f, 1f));
    let _e170 = CloudHash_u0028_vf2_u003b((&param_16));
    d = _e170;
    let _e171 = a;
    let _e172 = b;
    let _e174 = u[0u];
    let _e176 = c;
    let _e177 = d;
    let _e179 = u[0u];
    let _e182 = u[1u];
    return mix(mix(_e171, _e172, _e174), mix(_e176, _e177, _e179), _e182);
}

fn CloudLight_u0028_vf2_u003b_vf4_u003b_vf2_u003b(xy: ptr<function, vec2<f32>>, parameters: ptr<function, vec4<f32>>, offset: ptr<function, vec2<f32>>) -> f32 {
    var p_2: vec2<f32>;
    var cover: f32;
    var param_17: vec2<f32>;
    var param_18: vec2<f32>;
    var param_19: vec2<f32>;
    var threshold: f32;
    var cloud: f32;

    let _e147 = (*parameters)[0u];
    if (_e147 <= 0f) {
        return 1f;
    }
    let _e149 = (*xy);
    let _e150 = (*offset);
    let _e153 = (*parameters)[1u];
    p_2 = ((_e149 + _e150) * _e153);
    let _e155 = p_2;
    param_17 = _e155;
    let _e156 = CloudNoise_u0028_vf2_u003b((&param_17));
    let _e158 = p_2;
    param_18 = ((_e158 * 2.03f) + vec2(17.1f));
    let _e162 = CloudNoise_u0028_vf2_u003b((&param_18));
    let _e165 = p_2;
    param_19 = ((_e165 * 4.07f) + vec2(31.7f));
    let _e169 = CloudNoise_u0028_vf2_u003b((&param_19));
    cover = (((0.55f * _e156) + (0.3f * _e162)) + (0.15f * _e169));
    let _e173 = (*parameters)[2u];
    threshold = (1f - _e173);
    let _e175 = threshold;
    let _e177 = threshold;
    let _e179 = cover;
    cloud = smoothstep((_e175 - 0.12f), (_e177 + 0.12f), _e179);
    let _e182 = (*parameters)[0u];
    let _e183 = cloud;
    return (1f - (_e182 * _e183));
}

fn SunVisibility_u0028_vf3_u003b_vf3_u003b(worldPosition_2: ptr<function, vec3<f32>>, worldNormal_1: ptr<function, vec3<f32>>) -> f32 {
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

    let _e153 = unnamed.sunShadowParameters[0u];
    if (_e153 <= 0f) {
        return 1f;
    }
    let _e155 = (*worldNormal_1);
    let _e157 = unnamed.sunTowards;
    slope = (1f - clamp(dot(_e155, _e157.xyz), 0f, 1f));
    let _e162 = (*worldPosition_2);
    let _e163 = (*worldNormal_1);
    let _e164 = slope;
    let _e169 = unnamed.sunShadowParameters[3u];
    lifted = (_e162 + (_e163 * ((1.5f + (2f * _e164)) * _e169)));
    let _e173 = lifted;
    let _e179 = unnamed.sunViewProjection;
    clip = (vec4<f32>(_e173.x, _e173.y, _e173.z, 1f) * transpose(_e179));
    let _e182 = clip;
    let _e185 = clip[3u];
    ndc = (_e182.xyz / vec3(_e185));
    let _e189 = ndc[0u];
    let _e193 = ndc[1u];
    uv = vec2<f32>(((_e189 * 0.5f) + 0.5f), (0.5f - (_e193 * 0.5f)));
    let _e197 = uv;
    let _e200 = uv;
    let _e205 = ndc[2u];
    if ((any((_e197 < vec2<f32>(0f, 0f))) || any((_e200 > vec2<f32>(1f, 1f)))) || (_e205 >= 1f)) {
        return 1f;
    }
    let _e208 = (*worldPosition_2);
    turn = (6.2831855f * fract((52.982918f * fract(dot(_e208.xy, vec2<f32>(0.06711056f, 0.00583715f))))));
    let _e215 = turn;
    let _e217 = turn;
    let _e220 = turn;
    let _e222 = turn;
    rotation = mat2x2<f32>(vec2<f32>(cos(_e215), -(sin(_e217))), vec2<f32>(sin(_e220), cos(_e222)));
    let _e229 = unnamed.sunShadowParameters[2u];
    let _e232 = unnamed.sunShadowParameters[1u];
    radius_1 = ((_e229 * max(_e232, 0.25f)) * 1.5f);
    visible = 0f;
    i_1 = 0i;
    loop {
        let _e236 = i_1;
        if (_e236 < 12i) {
            let _e238 = i_1;
            indexable = array<vec2<f32>, 12>(vec2<f32>(-0.326f, -0.406f), vec2<f32>(-0.84f, -0.074f), vec2<f32>(-0.696f, 0.457f), vec2<f32>(-0.203f, 0.621f), vec2<f32>(0.962f, -0.195f), vec2<f32>(0.473f, -0.48f), vec2<f32>(0.519f, 0.767f), vec2<f32>(0.185f, -0.893f), vec2<f32>(0.507f, 0.064f), vec2<f32>(0.896f, 0.412f), vec2<f32>(-0.322f, -0.933f), vec2<f32>(-0.792f, -0.598f));
            let _e240 = indexable[_e238];
            let _e241 = rotation;
            offset_1 = (_e240 * _e241);
            let _e243 = i_1;
            indexable_1 = array<f32, 12>(0.1692835f, 0.070221f, 0.0727675f, 0.1239773f, 0.0423878f, 0.1173946f, 0.0523786f, 0.0551717f, 0.1726919f, 0.0416241f, 0.04149f, 0.040612f);
            let _e245 = indexable_1[_e243];
            let _e246 = uv;
            let _e247 = offset_1;
            let _e248 = radius_1;
            let _e250 = (_e246 + (_e247 * _e248));
            let _e252 = ndc[2u];
            let _e255 = vec3<f32>(_e250.x, _e250.y, _e252);
            let _e258 = textureSampleCompareLevel(sunShadowMap, sunShadowSampler, _e255.xy, _e255.z);
            let _e260 = visible;
            visible = (_e260 + (_e245 * _e258));
            continue;
        } else {
            break;
        }
        continuing {
            let _e262 = i_1;
            i_1 = (_e262 + 1i);
        }
    }
    let _e264 = visible;
    return _e264;
}

fn PaintedColor_u0028_vf3_u003b(color_2: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e137 = (*color_2);
    return _e137;
}

fn TexelColor_u0028_vf3_u003b(texel: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e137 = (*texel);
    return _e137;
}

fn PerturbNormal_u0028_vf3_u003b_vf3_u003b_f1_u003b_vf3_u003b(normal: ptr<function, vec3<f32>>, tangent: ptr<function, vec3<f32>>, handedness: ptr<function, f32>, mapped: ptr<function, vec3<f32>>) -> vec3<f32> {
    var n: vec3<f32>;
    var param_20: vec3<f32>;
    var t: vec3<f32>;
    var param_21: vec3<f32>;
    var b_1: vec3<f32>;
    var param_22: vec3<f32>;

    let _e146 = (*normal);
    param_20 = _e146;
    let _e147 = SafeNormalize_u0028_vf3_u003b((&param_20));
    n = _e147;
    let _e148 = (*tangent);
    param_21 = _e148;
    let _e149 = SafeNormalize_u0028_vf3_u003b((&param_21));
    t = _e149;
    let _e150 = n;
    let _e151 = t;
    let _e153 = (*handedness);
    b_1 = (cross(_e150, _e151) * _e153);
    let _e155 = t;
    let _e157 = (*mapped)[0u];
    let _e159 = b_1;
    let _e161 = (*mapped)[1u];
    let _e164 = n;
    let _e166 = (*mapped)[2u];
    param_22 = (((_e155 * _e157) + (_e159 * _e161)) + (_e164 * _e166));
    let _e169 = SafeNormalize_u0028_vf3_u003b((&param_22));
    return _e169;
}

fn u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf2_u002d_vf4_u002d_f1_u002d_f1_u002d_vf3_u002d_vf3_u002d_vf3_u002d_vf4_u002d_vf3_u002d_vf4_u002d_vf4_u002d_vf41_u003b(input: ptr<function, FSInput>) -> vec4<f32> {
    var texel_1: vec4<f32>;
    var uvDx: vec2<f32>;
    var uvDy: vec2<f32>;
    var shadingNormal: vec3<f32>;
    var worldNormal_2: vec3<f32>;
    var normalMapScale: f32;
    var mapped_1: vec3<f32>;
    var handedness_1: f32;
    var param_23: vec3<f32>;
    var param_24: vec3<f32>;
    var param_25: f32;
    var param_26: vec3<f32>;
    var param_27: vec3<f32>;
    var param_28: vec3<f32>;
    var param_29: f32;
    var param_30: vec3<f32>;
    var albedo: vec3<f32>;
    var param_31: vec3<f32>;
    var objectLight: vec3<f32>;
    var param_32: vec3<f32>;
    var normal_1: vec3<f32>;
    var param_33: vec3<f32>;
    var view: vec3<f32>;
    var param_34: vec3<f32>;
    var light_1: vec3<f32>;
    var lightDot: f32;
    var inWorld: bool;
    var litNormal: vec3<f32>;
    var param_35: vec3<f32>;
    var sunVisible: f32;
    var param_36: vec3<f32>;
    var param_37: vec3<f32>;
    var param_38: vec2<f32>;
    var param_39: vec4<f32>;
    var param_40: vec2<f32>;
    var sunLight: f32;
    var skyShade: vec3<f32>;
    var luminosity: f32;
    var dynamicLight: vec3<f32>;
    var param_41: vec3<f32>;
    var param_42: vec3<f32>;
    var lit: vec3<f32>;
    var diffuse: vec3<f32>;
    var param_43: f32;
    var param_44: vec3<f32>;
    var param_45: f32;
    var facing: f32;
    var rim: vec3<f32>;
    var towardsSun: f32;
    var surface_1: Surface;
    var color_3: vec4<f32>;
    var param_46: Surface;
    var param_47: vec3<f32>;
    var edge: f32;
    var param_48: f32;

    let _e193 = (*input).uv;
    let _e194 = textureSample(tex, s, _e193);
    texel_1 = _e194;
    let _e196 = (*input).uv;
    let _e197 = dpdx(_e196);
    uvDx = _e197;
    let _e199 = (*input).uv;
    let _e200 = dpdy(_e199);
    uvDy = _e200;
    let _e202 = (*input).normal;
    shadingNormal = _e202;
    let _e204 = (*input).worldNormal;
    worldNormal_2 = _e204;
    let _e207 = (*input).worldTangentAndNormalMapScale[3u];
    normalMapScale = _e207;
    let _e208 = normalMapScale;
    let _e212 = (*input).tangent[3u];
    if ((_e208 > 0f) && (_e212 != 0f)) {
        let _e216 = (*input).uv;
        let _e217 = uvDx;
        let _e218 = uvDy;
        let _e219 = textureSampleGrad(normalMap, normalSampler, _e216, _e217, _e218);
        mapped_1 = ((_e219.xyz * 2f) - vec3(1f));
        let _e224 = normalMapScale;
        let _e225 = mapped_1;
        let _e227 = (_e225.xy * _e224);
        mapped_1[0u] = _e227.x;
        mapped_1[1u] = _e227.y;
        let _e234 = (*input).tangent[3u];
        handedness_1 = select(-1f, 1f, (_e234 > 0f));
        let _e238 = (*input).normal;
        param_23 = _e238;
        let _e240 = (*input).tangent;
        param_24 = _e240.xyz;
        let _e242 = handedness_1;
        param_25 = _e242;
        let _e243 = mapped_1;
        param_26 = _e243;
        let _e244 = PerturbNormal_u0028_vf3_u003b_vf3_u003b_f1_u003b_vf3_u003b((&param_23), (&param_24), (&param_25), (&param_26));
        let _e246 = (*input).normal;
        shadingNormal = (_e244 * length(_e246));
        let _e250 = (*input).worldNormal;
        param_27 = _e250;
        let _e252 = (*input).worldTangentAndNormalMapScale;
        param_28 = _e252.xyz;
        let _e254 = handedness_1;
        param_29 = _e254;
        let _e255 = mapped_1;
        param_30 = _e255;
        let _e256 = PerturbNormal_u0028_vf3_u003b_vf3_u003b_f1_u003b_vf3_u003b((&param_27), (&param_28), (&param_29), (&param_30));
        worldNormal_2 = _e256;
    }
    let _e257 = texel_1;
    param_31 = _e257.xyz;
    let _e259 = TexelColor_u0028_vf3_u003b((&param_31));
    albedo = _e259;
    let _e261 = (*input).color;
    param_32 = _e261.xyz;
    let _e263 = PaintedColor_u0028_vf3_u003b((&param_32));
    objectLight = _e263;
    let _e264 = shadingNormal;
    param_33 = _e264;
    let _e265 = SafeNormalize_u0028_vf3_u003b((&param_33));
    normal_1 = _e265;
    let _e267 = (*input).viewVector;
    param_34 = _e267;
    let _e268 = SafeNormalize_u0028_vf3_u003b((&param_34));
    view = _e268;
    let _e270 = (*input).lightDirection;
    light_1 = _e270;
    let _e271 = shadingNormal;
    let _e272 = light_1;
    lightDot = dot(_e271, _e272);
    let _e276 = (*input).worldPositionAndDynamicLights[3u];
    inWorld = (_e276 > 0.5f);
    let _e278 = worldNormal_2;
    param_35 = _e278;
    let _e279 = SafeNormalize_u0028_vf3_u003b((&param_35));
    litNormal = _e279;
    sunVisible = 1f;
    let _e280 = inWorld;
    let _e283 = unnamed.sunShadowParameters[0u];
    if (_e280 && (_e283 > 0f)) {
        let _e287 = (*input).worldPositionAndDynamicLights;
        param_36 = _e287.xyz;
        let _e289 = litNormal;
        param_37 = _e289;
        let _e290 = SunVisibility_u0028_vf3_u003b_vf3_u003b((&param_36), (&param_37));
        let _e292 = (*input).worldPositionAndDynamicLights;
        param_38 = _e292.xy;
        let _e295 = unnamed.cloudParameters;
        param_39 = _e295;
        let _e297 = unnamed.cloudOffset;
        param_40 = _e297.xy;
        let _e299 = CloudLight_u0028_vf2_u003b_vf4_u003b_vf2_u003b((&param_38), (&param_39), (&param_40));
        sunVisible = (_e290 * _e299);
    }
    let _e303 = unnamed.sunShadowParameters[0u];
    let _e304 = sunVisible;
    sunLight = (1f - (_e303 * (1f - _e304)));
    let _e309 = unnamed.skyFill;
    let _e313 = unnamed.skyFill[3u];
    let _e314 = sunVisible;
    skyShade = mix(vec3<f32>(1f, 1f, 1f), _e309.xyz, vec3((_e313 * (1f - _e314))));
    let _e319 = lightDot;
    let _e322 = unnamed.diffuseCurve[0u];
    let _e324 = lightDot;
    let _e326 = sunLight;
    let _e331 = unnamed.diffuseCurve[1u];
    let _e335 = unnamed.diffuseCurve[2u];
    luminosity = max((((_e319 * _e322) * select(1f, _e326, (_e324 > 0f))) + _e331), _e335);
    dynamicLight = vec3<f32>(0f, 0f, 0f);
    let _e337 = inWorld;
    let _e338 = SurfaceReadsDiffuse_u0028_();
    if (_e337 && _e338) {
        let _e341 = (*input).worldPositionAndDynamicLights;
        param_41 = _e341.xyz;
        let _e343 = litNormal;
        param_42 = _e343;
        let _e344 = DynamicLighting_u0028_vf3_u003b_vf3_u003b((&param_41), (&param_42));
        dynamicLight = _e344;
    }
    let _e345 = objectLight;
    let _e346 = skyShade;
    let _e348 = luminosity;
    let _e350 = dynamicLight;
    lit = (((_e345 * _e346) * _e348) + _e350);
    let _e352 = KeepsLightAboveOne_u0028_();
    let _e353 = lit;
    let _e354 = lit;
    diffuse = select(clamp(_e354, vec3(0f), vec3(1f)), _e353, vec3(_e352));
    let _e360 = KeepsLightAboveOne_u0028_();
    let _e364 = unnamed.diffuseCurve[3u];
    param_43 = _e364;
    let _e365 = RollsOffHighlight_u0028_f1_u003b((&param_43));
    if (!(_e360) && _e365) {
        let _e367 = lit;
        param_44 = _e367;
        let _e370 = unnamed.diffuseCurve[3u];
        param_45 = _e370;
        let _e371 = RollOffHighlight_u0028_vf3_u003b_f1_u003b((&param_44), (&param_45));
        diffuse = _e371;
    }
    let _e372 = normal_1;
    let _e373 = view;
    facing = clamp(abs(dot(_e372, _e373)), 0f, 1f);
    let _e379 = unnamed.rimParameters[0u];
    let _e380 = facing;
    let _e384 = unnamed.rimParameters[1u];
    let _e387 = objectLight;
    rim = (_e387 * (_e379 * pow((1f - _e380), _e384)));
    let _e389 = inWorld;
    let _e392 = unnamed.sunTowards[3u];
    if (_e389 && (_e392 > 0f)) {
        let _e395 = litNormal;
        let _e397 = unnamed.sunTowards;
        let _e403 = sunVisible;
        towardsSun = (clamp(((dot(_e395, _e397.xyz) * 0.75f) + 0.25f), 0f, 1f) * _e403);
        let _e405 = rim;
        let _e406 = rim;
        let _e408 = unnamed.sunColor;
        let _e411 = towardsSun;
        let _e416 = unnamed.sunTowards[3u];
        rim = mix(_e405, ((_e406 * _e408.xyz) * (2f * _e411)), vec3(_e416));
    }
    let _e419 = albedo;
    surface_1.albedo = _e419;
    let _e421 = objectLight;
    surface_1.objectLight = _e421;
    let _e423 = diffuse;
    surface_1.diffuse = _e423;
    let _e425 = rim;
    surface_1.rim = _e425;
    let _e427 = normal_1;
    surface_1.normal = _e427;
    let _e429 = view;
    surface_1.view = _e429;
    let _e431 = light_1;
    surface_1.light = _e431;
    let _e433 = lightDot;
    surface_1.lightDot = _e433;
    let _e435 = sunLight;
    surface_1.sunLight = _e435;
    let _e438 = (*input).worldPositionAndDynamicLights;
    surface_1.worldPosition = _e438.xyz;
    let _e441 = litNormal;
    surface_1.worldNormal = _e441;
    let _e443 = inWorld;
    surface_1.inWorld = _e443;
    let _e446 = (*input).surfaceMaterial;
    surface_1.material = _e446;
    let _e448 = surface_1;
    param_46 = _e448;
    let _e449 = ShadeSurface_u0028_struct_u002d_Surface_u002d_vf3_u002d_vf3_u002d_vf3_u002d_vf3_u002d_vf3_u002d_vf3_u002d_vf3_u002d_f1_u002d_f1_u002d_vf3_u002d_vf3_u002d_b1_u002d_vf41_u003b((&param_46));
    param_47 = _e449;
    let _e450 = DrawColor_u0028_vf3_u003b((&param_47));
    let _e452 = texel_1[3u];
    let _e455 = (*input).color[3u];
    color_3 = vec4<f32>(_e450.x, _e450.y, _e450.z, (_e452 * _e455));
    let _e462 = unnamed_2.alphaToCoverage;
    if (_e462 != 0u) {
        let _e465 = color_3[3u];
        let _e467 = unnamed_2.alphaThreshold;
        let _e470 = color_3[3u];
        let _e471 = fwidth(_e470);
        edge = clamp((((_e465 - _e467) / max(_e471, 0.0001f)) + 0.5f), 0f, 1f);
        let _e476 = edge;
        let _e478 = color_3[3u];
        color_3[3u] = (_e478 * _e476);
        let _e482 = color_3[3u];
        if (_e482 <= 0f) {
            discard;
        }
    } else {
        let _e485 = unnamed_2.alphaDiscardEnabled;
        let _e488 = color_3[3u];
        let _e490 = unnamed_2.alphaThreshold;
        if ((_e485 != 0u) && (_e488 <= _e490)) {
            discard;
        }
    }
    let _e494 = unnamed_2.fogEnabled;
    let _e498 = unnamed.sceneFogColor[3u];
    if ((_e494 != 0u) && (_e498 > 0f)) {
        let _e501 = color_3;
        let _e503 = DrawFogColor_u0028_();
        let _e505 = (*input).eyeDepth;
        param_48 = _e505;
        let _e506 = EnhancedFogAmount_u0028_f1_u003b((&param_48));
        let _e508 = mix(_e501.xyz, _e503, vec3(_e506));
        color_3[0u] = _e508.x;
        color_3[1u] = _e508.y;
        color_3[2u] = _e508.z;
    }
    let _e515 = color_3;
    return _e515;
}

fn main_1() {
    var input_1: FSInput;
    var param_49: FSInput;

    let _e138 = input_u002e_pos_1;
    input_1.pos = _e138;
    let _e140 = input_u002e_uv_1;
    input_1.uv = _e140;
    let _e142 = input_u002e_color_1;
    input_1.color = _e142;
    let _e144 = input_u002e_fogFactor_1;
    input_1.fogFactor = _e144;
    let _e146 = input_u002e_eyeDepth_1;
    input_1.eyeDepth = _e146;
    let _e148 = input_u002e_normal_1;
    input_1.normal = _e148;
    let _e150 = input_u002e_viewVector_1;
    input_1.viewVector = _e150;
    let _e152 = input_u002e_lightDirection_1;
    input_1.lightDirection = _e152;
    let _e154 = input_u002e_worldPositionAndDynamicLights_1;
    input_1.worldPositionAndDynamicLights = _e154;
    let _e156 = input_u002e_worldNormal_1;
    input_1.worldNormal = _e156;
    let _e158 = input_u002e_tangent_1;
    input_1.tangent = _e158;
    let _e160 = input_u002e_worldTangentAndNormalMapScale_1;
    input_1.worldTangentAndNormalMapScale = _e160;
    let _e162 = input_u002e_surfaceMaterial_1;
    input_1.surfaceMaterial = _e162;
    let _e164 = input_1;
    param_49 = _e164;
    let _e165 = u0040_main_u0028_struct_u002d_FSInput_u002d_vf4_u002d_vf2_u002d_vf4_u002d_f1_u002d_f1_u002d_vf3_u002d_vf3_u002d_vf3_u002d_vf4_u002d_vf3_u002d_vf4_u002d_vf4_u002d_vf41_u003b((&param_49));
    u0040_entryPointOutput = _e165;
    return;
}

@fragment 
fn main(@builtin(position) input_u002e_pos: vec4<f32>, @location(0) input_u002e_uv: vec2<f32>, @location(1) input_u002e_color: vec4<f32>, @location(2) input_u002e_fogFactor: f32, @location(3) input_u002e_eyeDepth: f32, @location(4) input_u002e_normal: vec3<f32>, @location(5) input_u002e_viewVector: vec3<f32>, @location(6) @interpolate(flat, either) input_u002e_lightDirection: vec3<f32>, @location(7) input_u002e_worldPositionAndDynamicLights: vec4<f32>, @location(8) input_u002e_worldNormal: vec3<f32>, @location(9) input_u002e_tangent: vec4<f32>, @location(10) input_u002e_worldTangentAndNormalMapScale: vec4<f32>, @location(11) @interpolate(flat, either) input_u002e_surfaceMaterial: vec4<f32>) -> @location(0) vec4<f32> {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_uv_1 = input_u002e_uv;
    input_u002e_color_1 = input_u002e_color;
    input_u002e_fogFactor_1 = input_u002e_fogFactor;
    input_u002e_eyeDepth_1 = input_u002e_eyeDepth;
    input_u002e_normal_1 = input_u002e_normal;
    input_u002e_viewVector_1 = input_u002e_viewVector;
    input_u002e_lightDirection_1 = input_u002e_lightDirection;
    input_u002e_worldPositionAndDynamicLights_1 = input_u002e_worldPositionAndDynamicLights;
    input_u002e_worldNormal_1 = input_u002e_worldNormal;
    input_u002e_tangent_1 = input_u002e_tangent;
    input_u002e_worldTangentAndNormalMapScale_1 = input_u002e_worldTangentAndNormalMapScale;
    input_u002e_surfaceMaterial_1 = input_u002e_surfaceMaterial;
    main_1();
    let _e27 = u0040_entryPointOutput;
    return _e27;
}
