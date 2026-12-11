struct VSInput {
    pos: vec3<f32>,
    normal: vec3<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
    positionBoneIndex: i32,
    normalBoneIndex: i32,
}

struct VSOutput {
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

struct Skinning {
    mvp: mat4x4<f32>,
    bodyOriginAndScale: vec4<f32>,
    boneScaleAndRestPoseScale: vec4<f32>,
    palette: vec4<u32>,
    lightDirection: vec4<f32>,
    fogParameters: vec4<f32>,
    textureCoordinateMode: vec4<u32>,
    chromeParameters: vec4<f32>,
    textureCoordinateParameters: vec4<f32>,
    eyePosition: vec4<f32>,
    vertexToWorldRows: array<vec4<f32>, 3>,
    surfaceMaterial: vec4<f32>,
}

struct VertexOutput {
    @builtin(position) member: vec4<f32>,
    @location(0) member_1: vec2<f32>,
    @location(1) member_2: vec4<f32>,
    @location(2) member_3: f32,
    @location(3) member_4: f32,
    @location(4) member_5: vec3<f32>,
    @location(5) member_6: vec3<f32>,
    @location(6) @interpolate(flat, either) member_7: vec3<f32>,
    @location(7) member_8: vec4<f32>,
    @location(8) member_9: vec3<f32>,
    @location(9) member_10: vec4<f32>,
    @location(10) member_11: vec4<f32>,
    @location(11) @interpolate(flat, either) member_12: vec4<f32>,
}

@group(0) @binding(0) 
var boneTexels: texture_2d<u32>;
@group(1) @binding(0) 
var<uniform> unnamed: Skinning;
var<private> input_u002e_pos_1: vec3<f32>;
var<private> input_u002e_normal_1: vec3<f32>;
var<private> input_u002e_uv_1: vec2<f32>;
var<private> input_u002e_color_1: vec4<f32>;
var<private> input_u002e_positionBoneIndex_1: i32;
var<private> input_u002e_normalBoneIndex_1: i32;
var<private> u0040_entryPointOutput_u002e_pos: vec4<f32> = vec4<f32>(0f, 0f, 0f, 1f);
var<private> u0040_entryPointOutput_u002e_uv: vec2<f32>;
var<private> u0040_entryPointOutput_u002e_color: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_fogFactor: f32;
var<private> u0040_entryPointOutput_u002e_eyeDepth: f32;
var<private> u0040_entryPointOutput_u002e_normal: vec3<f32>;
var<private> u0040_entryPointOutput_u002e_viewVector: vec3<f32>;
var<private> u0040_entryPointOutput_u002e_lightDirection: vec3<f32>;
var<private> u0040_entryPointOutput_u002e_worldPositionAndDynamicLights: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_worldNormal: vec3<f32>;
var<private> u0040_entryPointOutput_u002e_tangent: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_worldTangentAndNormalMapScale: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_surfaceMaterial: vec4<f32>;
@group(0) @binding(1) 
var boneTexelSampler: sampler;

fn RollOffChannel_u0028_f1_u003b_f1_u003b(value: ptr<function, f32>, knee: ptr<function, f32>) -> f32 {
    var range: f32;

    let _e67 = (*knee);
    range = (1f - _e67);
    let _e69 = (*value);
    let _e70 = (*knee);
    let _e72 = (*knee);
    let _e73 = range;
    let _e74 = (*value);
    let _e75 = (*knee);
    let _e79 = range;
    let _e85 = (*value);
    return select(_e85, (_e72 + (_e73 * (1f - exp((-(max((_e74 - _e75), 0f)) / _e79))))), (_e69 > _e70));
}

fn RollOffHighlight_u0028_vf3_u003b_f1_u003b(color: ptr<function, vec3<f32>>, knee_1: ptr<function, f32>) -> vec3<f32> {
    var param: f32;
    var param_1: f32;
    var param_2: f32;
    var param_3: f32;
    var param_4: f32;
    var param_5: f32;

    let _e73 = (*color)[0u];
    param = _e73;
    let _e74 = (*knee_1);
    param_1 = _e74;
    let _e75 = RollOffChannel_u0028_f1_u003b_f1_u003b((&param), (&param_1));
    let _e77 = (*color)[1u];
    param_2 = _e77;
    let _e78 = (*knee_1);
    param_3 = _e78;
    let _e79 = RollOffChannel_u0028_f1_u003b_f1_u003b((&param_2), (&param_3));
    let _e81 = (*color)[2u];
    param_4 = _e81;
    let _e82 = (*knee_1);
    param_5 = _e82;
    let _e83 = RollOffChannel_u0028_f1_u003b_f1_u003b((&param_4), (&param_5));
    return clamp(vec3<f32>(_e75, _e79, _e83), vec3(0f), vec3(1f));
}

fn RollsOffHighlight_u0028_f1_u003b(knee_2: ptr<function, f32>) -> bool {
    let _e65 = (*knee_2);
    let _e67 = (*knee_2);
    return ((_e65 > 0f) && (_e67 < 1f));
}

fn getTextureCoordinates_u0028_vf2_u003b_vf3_u003b(restCoordinates: ptr<function, vec2<f32>>, normal: ptr<function, vec3<f32>>) -> vec2<f32> {
    var mode: u32;
    var chromeWave: f32;
    var chromeWave2_: f32;
    var chromeLight: vec2<f32>;
    var offset: vec2<f32>;
    var u: f32;
    var lightDot: f32;
    var scale: f32;
    var uScale: f32;
    var lightScale: f32;
    var waveScale: f32;
    var coordinate: f32;
    var coordinate_1: f32;

    let _e81 = unnamed.textureCoordinateMode[0u];
    mode = _e81;
    let _e84 = unnamed.chromeParameters[0u];
    chromeWave = _e84;
    let _e87 = unnamed.chromeParameters[1u];
    chromeWave2_ = _e87;
    let _e89 = unnamed.chromeParameters;
    chromeLight = _e89.zw;
    let _e92 = unnamed.textureCoordinateParameters;
    offset = _e92.xy;
    let _e94 = mode;
    if (_e94 == 1u) {
        let _e97 = (*normal)[2u];
        let _e99 = chromeWave;
        let _e102 = (*normal)[1u];
        let _e104 = chromeWave;
        return vec2<f32>(((_e97 * 0.5f) + _e99), ((_e102 * 0.5f) + (_e104 * 2f)));
    }
    let _e108 = mode;
    if (_e108 == 2u) {
        let _e111 = (*normal)[2u];
        let _e113 = (*normal)[0u];
        let _e116 = chromeWave2_;
        let _e120 = (*normal)[1u];
        let _e122 = (*normal)[0u];
        let _e124 = chromeWave2_;
        return vec2<f32>((((_e111 + _e113) * 0.8f) + (_e116 * 2f)), ((_e120 + _e122) + (_e124 * 3f)));
    }
    let _e128 = mode;
    if (_e128 == 3u) {
        let _e130 = (*normal);
        u = dot(_e130, vec3<f32>(0f, -0.1f, -0.8f));
        let _e132 = u;
        let _e133 = u;
        return vec2<f32>(_e132, (1f - _e133));
    }
    let _e136 = mode;
    let _e138 = mode;
    if ((_e136 == 4u) || (_e138 == 5u)) {
        let _e141 = (*normal);
        let _e142 = chromeLight;
        lightDot = dot(_e141, vec3<f32>(_e142.x, _e142.y, 1f));
        let _e147 = mode;
        scale = select(2.5f, 0.5f, (_e147 == 4u));
        let _e150 = mode;
        uScale = select(3f, 0.5f, (_e150 == 4u));
        let _e153 = mode;
        lightScale = select(5f, 3f, (_e153 == 4u));
        let _e156 = mode;
        waveScale = select(1f, 3f, (_e156 == 4u));
        let _e159 = lightDot;
        let _e161 = (*normal)[1u];
        let _e162 = uScale;
        let _e166 = chromeLight[1u];
        let _e167 = lightScale;
        let _e170 = lightDot;
        let _e173 = (*normal)[2u];
        let _e174 = scale;
        let _e177 = chromeWave;
        let _e178 = waveScale;
        let _e182 = offset;
        return (vec2<f32>(((_e159 + (_e161 * _e162)) + (_e166 * _e167)), (((1f - _e170) - (_e173 * _e174)) - (_e177 * _e178))) + _e182);
    }
    let _e184 = mode;
    if (_e184 == 6u) {
        let _e187 = (*normal)[2u];
        let _e189 = (*normal)[0u];
        let _e192 = chromeWave2_;
        coordinate = (((_e187 + _e189) * 0.8f) + (_e192 * 2f));
        let _e195 = coordinate;
        return vec2(_e195);
    }
    let _e197 = mode;
    if (_e197 == 7u) {
        let _e200 = (*normal)[2u];
        let _e202 = (*normal)[0u];
        let _e207 = unnamed.textureCoordinateParameters[2u];
        coordinate_1 = (((_e200 + _e202) * 0.8f) + _e207);
        let _e209 = coordinate_1;
        return vec2(_e209);
    }
    let _e211 = mode;
    if (_e211 == 8u) {
        let _e213 = (*normal);
        let _e215 = (*restCoordinates);
        let _e217 = offset;
        return ((_e213.xy * _e215) + _e217);
    }
    let _e219 = mode;
    if (_e219 == 9u) {
        let _e222 = (*normal)[2u];
        let _e226 = (*normal)[1u];
        return vec2<f32>(((_e222 * 0.5f) + 0.2f), ((_e226 * 0.5f) + 0.5f));
    }
    let _e230 = (*restCoordinates);
    return _e230;
}

fn WebTierTexel_u0028_u1_u003b_u1_u003b(index: ptr<function, u32>, width: ptr<function, u32>) -> vec3<i32> {
    let _e66 = (*index);
    let _e67 = (*width);
    let _e70 = (*index);
    let _e71 = (*width);
    return vec3<i32>(bitcast<i32>((_e66 % _e67)), bitcast<i32>((_e70 / _e71)), 0i);
}

fn loadBoneRow_u0028_u1_u003b(row: ptr<function, u32>) -> vec4<f32> {
    var param_6: u32;
    var param_7: u32;
    var param_8: u32;
    var param_9: u32;

    let _e69 = (*row);
    param_6 = _e69;
    param_7 = 1024u;
    let _e70 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param_6), (&param_7));
    let _e72 = (*row);
    param_8 = _e72;
    param_9 = 1024u;
    let _e73 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param_8), (&param_9));
    let _e75 = textureLoad(boneTexels, _e70.xy, _e73.z);
    return bitcast<vec4<f32>>(_e75);
}

fn loadBone_u0028_u1_u003b_vf4_u003b_vf4_u003b_vf4_u003b(boneIndex: ptr<function, u32>, row0_: ptr<function, vec4<f32>>, row1_: ptr<function, vec4<f32>>, row2_: ptr<function, vec4<f32>>) {
    var row_1: u32;
    var param_10: u32;
    var param_11: u32;
    var param_12: u32;

    let _e74 = unnamed.palette[0u];
    let _e75 = (*boneIndex);
    row_1 = (_e74 + (_e75 * 3u));
    let _e78 = row_1;
    param_10 = _e78;
    let _e79 = loadBoneRow_u0028_u1_u003b((&param_10));
    (*row0_) = _e79;
    let _e80 = row_1;
    param_11 = (_e80 + 1u);
    let _e82 = loadBoneRow_u0028_u1_u003b((&param_11));
    (*row1_) = _e82;
    let _e83 = row_1;
    param_12 = (_e83 + 2u);
    let _e85 = loadBoneRow_u0028_u1_u003b((&param_12));
    (*row2_) = _e85;
    return;
}

fn transformNormal_u0028_vf3_u003b_i1_u003b(normal_1: ptr<function, vec3<f32>>, boneIndex_1: ptr<function, i32>) -> vec3<f32> {
    var row0_1: vec4<f32>;
    var row1_1: vec4<f32>;
    var row2_1: vec4<f32>;
    var param_13: u32;
    var param_14: vec4<f32>;
    var param_15: vec4<f32>;
    var param_16: vec4<f32>;

    let _e73 = (*boneIndex_1);
    let _e75 = (*boneIndex_1);
    let _e78 = unnamed.palette[1u];
    if ((_e73 < 0i) || (_e75 >= bitcast<i32>(_e78))) {
        let _e82 = (*normal_1);
        return _e82;
    }
    let _e83 = (*boneIndex_1);
    param_13 = bitcast<u32>(_e83);
    loadBone_u0028_u1_u003b_vf4_u003b_vf4_u003b_vf4_u003b((&param_13), (&param_14), (&param_15), (&param_16));
    let _e85 = param_14;
    row0_1 = _e85;
    let _e86 = param_15;
    row1_1 = _e86;
    let _e87 = param_16;
    row2_1 = _e87;
    let _e88 = row0_1;
    let _e90 = (*normal_1);
    let _e92 = row1_1;
    let _e94 = (*normal_1);
    let _e96 = row2_1;
    let _e98 = (*normal_1);
    return vec3<f32>(dot(_e88.xyz, _e90), dot(_e92.xyz, _e94), dot(_e96.xyz, _e98));
}

fn placeBody_u0028_vf3_u003b(transformed: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e67 = unnamed.palette[2u];
    if (_e67 != 0u) {
        let _e70 = unnamed.bodyOriginAndScale;
        let _e72 = (*transformed);
        let _e75 = unnamed.bodyOriginAndScale[3u];
        (*transformed) = (_e70.xyz + (_e72 * _e75));
    }
    let _e78 = (*transformed);
    return _e78;
}

fn transformPosition_u0028_vf3_u003b_i1_u003b(position: ptr<function, vec3<f32>>, boneIndex_2: ptr<function, i32>) -> vec3<f32> {
    var row0_2: vec4<f32>;
    var row1_2: vec4<f32>;
    var row2_2: vec4<f32>;
    var param_17: u32;
    var param_18: vec4<f32>;
    var param_19: vec4<f32>;
    var param_20: vec4<f32>;
    var restScale: f32;
    var restPosition: vec4<f32>;
    var transformed_1: vec3<f32>;
    var param_21: vec3<f32>;

    let _e77 = (*boneIndex_2);
    let _e79 = (*boneIndex_2);
    let _e82 = unnamed.palette[1u];
    if ((_e77 < 0i) || (_e79 >= bitcast<i32>(_e82))) {
        let _e86 = (*position);
        return _e86;
    }
    let _e87 = (*boneIndex_2);
    param_17 = bitcast<u32>(_e87);
    loadBone_u0028_u1_u003b_vf4_u003b_vf4_u003b_vf4_u003b((&param_17), (&param_18), (&param_19), (&param_20));
    let _e89 = param_18;
    row0_2 = _e89;
    let _e90 = param_19;
    row1_2 = _e90;
    let _e91 = param_20;
    row2_2 = _e91;
    let _e94 = unnamed.boneScaleAndRestPoseScale[0u];
    if (_e94 == 1f) {
        let _e98 = unnamed.boneScaleAndRestPoseScale[1u];
        let _e102 = unnamed.boneScaleAndRestPoseScale[1u];
        restScale = select(1f, _e102, (_e98 != 0f));
        let _e104 = (*position);
        let _e105 = restScale;
        let _e106 = (_e104 * _e105);
        restPosition = vec4<f32>(_e106.x, _e106.y, _e106.z, 1f);
        let _e111 = row0_2;
        let _e112 = restPosition;
        let _e114 = row1_2;
        let _e115 = restPosition;
        let _e117 = row2_2;
        let _e118 = restPosition;
        transformed_1 = vec3<f32>(dot(_e111, _e112), dot(_e114, _e115), dot(_e117, _e118));
    } else {
        let _e121 = row0_2;
        let _e123 = (*position);
        let _e125 = row1_2;
        let _e127 = (*position);
        let _e129 = row2_2;
        let _e131 = (*position);
        transformed_1 = vec3<f32>(dot(_e121.xyz, _e123), dot(_e125.xyz, _e127), dot(_e129.xyz, _e131));
        let _e134 = transformed_1;
        let _e137 = unnamed.boneScaleAndRestPoseScale[0u];
        let _e140 = row0_2[3u];
        let _e142 = row1_2[3u];
        let _e144 = row2_2[3u];
        transformed_1 = ((_e134 * _e137) + vec3<f32>(_e140, _e142, _e144));
    }
    let _e147 = transformed_1;
    param_21 = _e147;
    let _e148 = placeBody_u0028_vf3_u003b((&param_21));
    return _e148;
}

fn u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf3_u002d_vf2_u002d_vf4_u002d_i1_u002d_i11_u003b(input: ptr<function, VSInput>) -> VSOutput {
    var skinnedPosition: vec3<f32>;
    var param_22: vec3<f32>;
    var param_23: i32;
    var skinnedNormal: vec3<f32>;
    var param_24: vec3<f32>;
    var param_25: i32;
    var output: VSOutput;
    var param_26: vec2<f32>;
    var param_27: vec3<f32>;
    var luminosity: f32;
    var param_28: f32;
    var param_29: vec3<f32>;
    var param_30: f32;
    var range_1: f32;
    var position_1: vec4<f32>;

    let _e81 = (*input).pos;
    param_22 = _e81;
    let _e83 = (*input).positionBoneIndex;
    param_23 = _e83;
    let _e84 = transformPosition_u0028_vf3_u003b_i1_u003b((&param_22), (&param_23));
    skinnedPosition = _e84;
    let _e86 = (*input).normal;
    param_24 = _e86;
    let _e88 = (*input).normalBoneIndex;
    param_25 = _e88;
    let _e89 = transformNormal_u0028_vf3_u003b_i1_u003b((&param_24), (&param_25));
    skinnedNormal = _e89;
    let _e90 = skinnedPosition;
    let _e96 = unnamed.mvp;
    output.pos = (vec4<f32>(_e90.x, _e90.y, _e90.z, 1f) * transpose(_e96));
    let _e101 = (*input).uv;
    param_26 = _e101;
    let _e102 = skinnedNormal;
    param_27 = _e102;
    let _e103 = getTextureCoordinates_u0028_vf2_u003b_vf3_u003b((&param_26), (&param_27));
    output.uv = _e103;
    let _e106 = (*input).color;
    output.color = _e106;
    let _e110 = unnamed.palette[3u];
    if (_e110 == 1u) {
        let _e112 = skinnedNormal;
        let _e114 = unnamed.lightDirection;
        luminosity = max(((dot(_e112, _e114.xyz) * 0.8f) + 0.4f), 0.2f);
        let _e121 = output.color;
        let _e123 = luminosity;
        let _e127 = clamp((_e121.xyz * _e123), vec3(0f), vec3(1f));
        output.color[0u] = _e127.x;
        output.color[1u] = _e127.y;
        output.color[2u] = _e127.z;
        let _e139 = unnamed.lightDirection[3u];
        param_28 = _e139;
        let _e140 = RollsOffHighlight_u0028_f1_u003b((&param_28));
        if _e140 {
            let _e142 = (*input).color;
            let _e144 = luminosity;
            param_29 = (_e142.xyz * _e144);
            let _e148 = unnamed.lightDirection[3u];
            param_30 = _e148;
            let _e149 = RollOffHighlight_u0028_vf3_u003b_f1_u003b((&param_29), (&param_30));
            output.color[0u] = _e149.x;
            output.color[1u] = _e149.y;
            output.color[2u] = _e149.z;
        }
    }
    let _e161 = unnamed.fogParameters[1u];
    let _e164 = unnamed.fogParameters[0u];
    range_1 = (_e161 - _e164);
    let _e166 = range_1;
    let _e170 = unnamed.fogParameters[1u];
    let _e173 = output.pos[3u];
    let _e176 = range_1;
    output.fogFactor = select(1f, clamp(((_e170 - abs(_e173)) / _e176), 0f, 1f), (_e166 > 0.001f));
    let _e183 = output.pos[3u];
    output.eyeDepth = abs(_e183);
    let _e186 = skinnedNormal;
    output.normal = _e186;
    let _e189 = unnamed.eyePosition;
    let _e191 = skinnedPosition;
    output.viewVector = (_e189.xyz - _e191);
    let _e195 = unnamed.lightDirection;
    output.lightDirection = _e195.xyz;
    let _e199 = unnamed.surfaceMaterial;
    output.surfaceMaterial = _e199;
    let _e201 = skinnedPosition;
    position_1 = vec4<f32>(_e201.x, _e201.y, _e201.z, 1f);
    let _e208 = unnamed.vertexToWorldRows[0i];
    let _e209 = position_1;
    let _e213 = unnamed.vertexToWorldRows[1i];
    let _e214 = position_1;
    let _e218 = unnamed.vertexToWorldRows[2i];
    let _e219 = position_1;
    let _e223 = unnamed.palette[3u];
    output.worldPositionAndDynamicLights = vec4<f32>(dot(_e208, _e209), dot(_e213, _e214), dot(_e218, _e219), select(0f, 1f, (_e223 == 3u)));
    let _e230 = unnamed.vertexToWorldRows[0i];
    let _e232 = skinnedNormal;
    let _e236 = unnamed.vertexToWorldRows[1i];
    let _e238 = skinnedNormal;
    let _e242 = unnamed.vertexToWorldRows[2i];
    let _e244 = skinnedNormal;
    output.worldNormal = vec3<f32>(dot(_e230.xyz, _e232), dot(_e236.xyz, _e238), dot(_e242.xyz, _e244));
    output.tangent = vec4<f32>(0f, 0f, 0f, 0f);
    let _e251 = unnamed.vertexToWorldRows[0i];
    let _e256 = unnamed.vertexToWorldRows[1i];
    let _e261 = unnamed.vertexToWorldRows[2i];
    let _e266 = unnamed.textureCoordinateParameters[3u];
    output.worldTangentAndNormalMapScale = vec4<f32>(dot(_e251.xyz, vec3<f32>(0f, 0f, 0f)), dot(_e256.xyz, vec3<f32>(0f, 0f, 0f)), dot(_e261.xyz, vec3<f32>(0f, 0f, 0f)), select(0f, _e266, false));
    let _e270 = output;
    return _e270;
}

fn main_1() {
    var input_1: VSInput;
    var flattenTemp: VSOutput;
    var param_31: VSInput;

    let _e67 = input_u002e_pos_1;
    input_1.pos = _e67;
    let _e69 = input_u002e_normal_1;
    input_1.normal = _e69;
    let _e71 = input_u002e_uv_1;
    input_1.uv = _e71;
    let _e73 = input_u002e_color_1;
    input_1.color = _e73;
    let _e75 = input_u002e_positionBoneIndex_1;
    input_1.positionBoneIndex = _e75;
    let _e77 = input_u002e_normalBoneIndex_1;
    input_1.normalBoneIndex = _e77;
    let _e79 = input_1;
    param_31 = _e79;
    let _e80 = u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf3_u002d_vf2_u002d_vf4_u002d_i1_u002d_i11_u003b((&param_31));
    flattenTemp = _e80;
    let _e82 = flattenTemp.pos;
    u0040_entryPointOutput_u002e_pos = _e82;
    let _e84 = flattenTemp.uv;
    u0040_entryPointOutput_u002e_uv = _e84;
    let _e86 = flattenTemp.color;
    u0040_entryPointOutput_u002e_color = _e86;
    let _e88 = flattenTemp.fogFactor;
    u0040_entryPointOutput_u002e_fogFactor = _e88;
    let _e90 = flattenTemp.eyeDepth;
    u0040_entryPointOutput_u002e_eyeDepth = _e90;
    let _e92 = flattenTemp.normal;
    u0040_entryPointOutput_u002e_normal = _e92;
    let _e94 = flattenTemp.viewVector;
    u0040_entryPointOutput_u002e_viewVector = _e94;
    let _e96 = flattenTemp.lightDirection;
    u0040_entryPointOutput_u002e_lightDirection = _e96;
    let _e98 = flattenTemp.worldPositionAndDynamicLights;
    u0040_entryPointOutput_u002e_worldPositionAndDynamicLights = _e98;
    let _e100 = flattenTemp.worldNormal;
    u0040_entryPointOutput_u002e_worldNormal = _e100;
    let _e102 = flattenTemp.tangent;
    u0040_entryPointOutput_u002e_tangent = _e102;
    let _e104 = flattenTemp.worldTangentAndNormalMapScale;
    u0040_entryPointOutput_u002e_worldTangentAndNormalMapScale = _e104;
    let _e106 = flattenTemp.surfaceMaterial;
    u0040_entryPointOutput_u002e_surfaceMaterial = _e106;
    return;
}

@vertex 
fn main(@location(0) input_u002e_pos: vec3<f32>, @location(1) input_u002e_normal: vec3<f32>, @location(2) input_u002e_uv: vec2<f32>, @location(3) input_u002e_color: vec4<f32>, @location(4) input_u002e_positionBoneIndex: i32, @location(5) input_u002e_normalBoneIndex: i32) -> VertexOutput {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_normal_1 = input_u002e_normal;
    input_u002e_uv_1 = input_u002e_uv;
    input_u002e_color_1 = input_u002e_color;
    input_u002e_positionBoneIndex_1 = input_u002e_positionBoneIndex;
    input_u002e_normalBoneIndex_1 = input_u002e_normalBoneIndex;
    main_1();
    let _e25 = u0040_entryPointOutput_u002e_pos;
    let _e26 = u0040_entryPointOutput_u002e_uv;
    let _e27 = u0040_entryPointOutput_u002e_color;
    let _e28 = u0040_entryPointOutput_u002e_fogFactor;
    let _e29 = u0040_entryPointOutput_u002e_eyeDepth;
    let _e30 = u0040_entryPointOutput_u002e_normal;
    let _e31 = u0040_entryPointOutput_u002e_viewVector;
    let _e32 = u0040_entryPointOutput_u002e_lightDirection;
    let _e33 = u0040_entryPointOutput_u002e_worldPositionAndDynamicLights;
    let _e34 = u0040_entryPointOutput_u002e_worldNormal;
    let _e35 = u0040_entryPointOutput_u002e_tangent;
    let _e36 = u0040_entryPointOutput_u002e_worldTangentAndNormalMapScale;
    let _e37 = u0040_entryPointOutput_u002e_surfaceMaterial;
    return VertexOutput(_e25, _e26, _e27, _e28, _e29, _e30, _e31, _e32, _e33, _e34, _e35, _e36, _e37);
}
