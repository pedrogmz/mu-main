struct VSInput {
    pos: vec3<f32>,
    normal: vec3<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
    positionBoneIndex: i32,
    normalBoneIndex: i32,
    joints: vec4<u32>,
    weights: vec4<f32>,
    tangent: vec4<f32>,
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
var<private> input_u002e_joints_1: vec4<u32>;
var<private> input_u002e_weights_1: vec4<f32>;
var<private> input_u002e_tangent_1: vec4<f32>;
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

    let _e69 = (*knee);
    range = (1f - _e69);
    let _e71 = (*value);
    let _e72 = (*knee);
    let _e74 = (*knee);
    let _e75 = range;
    let _e76 = (*value);
    let _e77 = (*knee);
    let _e81 = range;
    let _e87 = (*value);
    return select(_e87, (_e74 + (_e75 * (1f - exp((-(max((_e76 - _e77), 0f)) / _e81))))), (_e71 > _e72));
}

fn RollOffHighlight_u0028_vf3_u003b_f1_u003b(color: ptr<function, vec3<f32>>, knee_1: ptr<function, f32>) -> vec3<f32> {
    var param: f32;
    var param_1: f32;
    var param_2: f32;
    var param_3: f32;
    var param_4: f32;
    var param_5: f32;

    let _e75 = (*color)[0u];
    param = _e75;
    let _e76 = (*knee_1);
    param_1 = _e76;
    let _e77 = RollOffChannel_u0028_f1_u003b_f1_u003b((&param), (&param_1));
    let _e79 = (*color)[1u];
    param_2 = _e79;
    let _e80 = (*knee_1);
    param_3 = _e80;
    let _e81 = RollOffChannel_u0028_f1_u003b_f1_u003b((&param_2), (&param_3));
    let _e83 = (*color)[2u];
    param_4 = _e83;
    let _e84 = (*knee_1);
    param_5 = _e84;
    let _e85 = RollOffChannel_u0028_f1_u003b_f1_u003b((&param_4), (&param_5));
    return clamp(vec3<f32>(_e77, _e81, _e85), vec3(0f), vec3(1f));
}

fn RollsOffHighlight_u0028_f1_u003b(knee_2: ptr<function, f32>) -> bool {
    let _e67 = (*knee_2);
    let _e69 = (*knee_2);
    return ((_e67 > 0f) && (_e69 < 1f));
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

    let _e83 = unnamed.textureCoordinateMode[0u];
    mode = _e83;
    let _e86 = unnamed.chromeParameters[0u];
    chromeWave = _e86;
    let _e89 = unnamed.chromeParameters[1u];
    chromeWave2_ = _e89;
    let _e91 = unnamed.chromeParameters;
    chromeLight = _e91.zw;
    let _e94 = unnamed.textureCoordinateParameters;
    offset = _e94.xy;
    let _e96 = mode;
    if (_e96 == 1u) {
        let _e99 = (*normal)[2u];
        let _e101 = chromeWave;
        let _e104 = (*normal)[1u];
        let _e106 = chromeWave;
        return vec2<f32>(((_e99 * 0.5f) + _e101), ((_e104 * 0.5f) + (_e106 * 2f)));
    }
    let _e110 = mode;
    if (_e110 == 2u) {
        let _e113 = (*normal)[2u];
        let _e115 = (*normal)[0u];
        let _e118 = chromeWave2_;
        let _e122 = (*normal)[1u];
        let _e124 = (*normal)[0u];
        let _e126 = chromeWave2_;
        return vec2<f32>((((_e113 + _e115) * 0.8f) + (_e118 * 2f)), ((_e122 + _e124) + (_e126 * 3f)));
    }
    let _e130 = mode;
    if (_e130 == 3u) {
        let _e132 = (*normal);
        u = dot(_e132, vec3<f32>(0f, -0.1f, -0.8f));
        let _e134 = u;
        let _e135 = u;
        return vec2<f32>(_e134, (1f - _e135));
    }
    let _e138 = mode;
    let _e140 = mode;
    if ((_e138 == 4u) || (_e140 == 5u)) {
        let _e143 = (*normal);
        let _e144 = chromeLight;
        lightDot = dot(_e143, vec3<f32>(_e144.x, _e144.y, 1f));
        let _e149 = mode;
        scale = select(2.5f, 0.5f, (_e149 == 4u));
        let _e152 = mode;
        uScale = select(3f, 0.5f, (_e152 == 4u));
        let _e155 = mode;
        lightScale = select(5f, 3f, (_e155 == 4u));
        let _e158 = mode;
        waveScale = select(1f, 3f, (_e158 == 4u));
        let _e161 = lightDot;
        let _e163 = (*normal)[1u];
        let _e164 = uScale;
        let _e168 = chromeLight[1u];
        let _e169 = lightScale;
        let _e172 = lightDot;
        let _e175 = (*normal)[2u];
        let _e176 = scale;
        let _e179 = chromeWave;
        let _e180 = waveScale;
        let _e184 = offset;
        return (vec2<f32>(((_e161 + (_e163 * _e164)) + (_e168 * _e169)), (((1f - _e172) - (_e175 * _e176)) - (_e179 * _e180))) + _e184);
    }
    let _e186 = mode;
    if (_e186 == 6u) {
        let _e189 = (*normal)[2u];
        let _e191 = (*normal)[0u];
        let _e194 = chromeWave2_;
        coordinate = (((_e189 + _e191) * 0.8f) + (_e194 * 2f));
        let _e197 = coordinate;
        return vec2(_e197);
    }
    let _e199 = mode;
    if (_e199 == 7u) {
        let _e202 = (*normal)[2u];
        let _e204 = (*normal)[0u];
        let _e209 = unnamed.textureCoordinateParameters[2u];
        coordinate_1 = (((_e202 + _e204) * 0.8f) + _e209);
        let _e211 = coordinate_1;
        return vec2(_e211);
    }
    let _e213 = mode;
    if (_e213 == 8u) {
        let _e215 = (*normal);
        let _e217 = (*restCoordinates);
        let _e219 = offset;
        return ((_e215.xy * _e217) + _e219);
    }
    let _e221 = mode;
    if (_e221 == 9u) {
        let _e224 = (*normal)[2u];
        let _e228 = (*normal)[1u];
        return vec2<f32>(((_e224 * 0.5f) + 0.2f), ((_e228 * 0.5f) + 0.5f));
    }
    let _e232 = (*restCoordinates);
    return _e232;
}

fn WebTierTexel_u0028_u1_u003b_u1_u003b(index: ptr<function, u32>, width: ptr<function, u32>) -> vec3<i32> {
    let _e68 = (*index);
    let _e69 = (*width);
    let _e72 = (*index);
    let _e73 = (*width);
    return vec3<i32>(bitcast<i32>((_e68 % _e69)), bitcast<i32>((_e72 / _e73)), 0i);
}

fn loadBoneRow_u0028_u1_u003b(row: ptr<function, u32>) -> vec4<f32> {
    var param_6: u32;
    var param_7: u32;
    var param_8: u32;
    var param_9: u32;

    let _e71 = (*row);
    param_6 = _e71;
    param_7 = 1024u;
    let _e72 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param_6), (&param_7));
    let _e74 = (*row);
    param_8 = _e74;
    param_9 = 1024u;
    let _e75 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param_8), (&param_9));
    let _e77 = textureLoad(boneTexels, _e72.xy, _e75.z);
    return bitcast<vec4<f32>>(_e77);
}

fn loadBone_u0028_u1_u003b_vf4_u003b_vf4_u003b_vf4_u003b(boneIndex: ptr<function, u32>, row0_: ptr<function, vec4<f32>>, row1_: ptr<function, vec4<f32>>, row2_: ptr<function, vec4<f32>>) {
    var row_1: u32;
    var param_10: u32;
    var param_11: u32;
    var param_12: u32;

    let _e76 = unnamed.palette[0u];
    let _e77 = (*boneIndex);
    row_1 = (_e76 + (_e77 * 3u));
    let _e80 = row_1;
    param_10 = _e80;
    let _e81 = loadBoneRow_u0028_u1_u003b((&param_10));
    (*row0_) = _e81;
    let _e82 = row_1;
    param_11 = (_e82 + 1u);
    let _e84 = loadBoneRow_u0028_u1_u003b((&param_11));
    (*row1_) = _e84;
    let _e85 = row_1;
    param_12 = (_e85 + 2u);
    let _e87 = loadBoneRow_u0028_u1_u003b((&param_12));
    (*row2_) = _e87;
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

    let _e75 = (*boneIndex_1);
    let _e77 = (*boneIndex_1);
    let _e80 = unnamed.palette[1u];
    if ((_e75 < 0i) || (_e77 >= bitcast<i32>(_e80))) {
        let _e84 = (*normal_1);
        return _e84;
    }
    let _e85 = (*boneIndex_1);
    param_13 = bitcast<u32>(_e85);
    loadBone_u0028_u1_u003b_vf4_u003b_vf4_u003b_vf4_u003b((&param_13), (&param_14), (&param_15), (&param_16));
    let _e87 = param_14;
    row0_1 = _e87;
    let _e88 = param_15;
    row1_1 = _e88;
    let _e89 = param_16;
    row2_1 = _e89;
    let _e90 = row0_1;
    let _e92 = (*normal_1);
    let _e94 = row1_1;
    let _e96 = (*normal_1);
    let _e98 = row2_1;
    let _e100 = (*normal_1);
    return vec3<f32>(dot(_e90.xyz, _e92), dot(_e94.xyz, _e96), dot(_e98.xyz, _e100));
}

fn placeBody_u0028_vf3_u003b(transformed: ptr<function, vec3<f32>>) -> vec3<f32> {
    let _e69 = unnamed.palette[2u];
    if (_e69 != 0u) {
        let _e72 = unnamed.bodyOriginAndScale;
        let _e74 = (*transformed);
        let _e77 = unnamed.bodyOriginAndScale[3u];
        (*transformed) = (_e72.xyz + (_e74 * _e77));
    }
    let _e80 = (*transformed);
    return _e80;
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

    let _e79 = (*boneIndex_2);
    let _e81 = (*boneIndex_2);
    let _e84 = unnamed.palette[1u];
    if ((_e79 < 0i) || (_e81 >= bitcast<i32>(_e84))) {
        let _e88 = (*position);
        return _e88;
    }
    let _e89 = (*boneIndex_2);
    param_17 = bitcast<u32>(_e89);
    loadBone_u0028_u1_u003b_vf4_u003b_vf4_u003b_vf4_u003b((&param_17), (&param_18), (&param_19), (&param_20));
    let _e91 = param_18;
    row0_2 = _e91;
    let _e92 = param_19;
    row1_2 = _e92;
    let _e93 = param_20;
    row2_2 = _e93;
    let _e96 = unnamed.boneScaleAndRestPoseScale[0u];
    if (_e96 == 1f) {
        let _e100 = unnamed.boneScaleAndRestPoseScale[1u];
        let _e104 = unnamed.boneScaleAndRestPoseScale[1u];
        restScale = select(1f, _e104, (_e100 != 0f));
        let _e106 = (*position);
        let _e107 = restScale;
        let _e108 = (_e106 * _e107);
        restPosition = vec4<f32>(_e108.x, _e108.y, _e108.z, 1f);
        let _e113 = row0_2;
        let _e114 = restPosition;
        let _e116 = row1_2;
        let _e117 = restPosition;
        let _e119 = row2_2;
        let _e120 = restPosition;
        transformed_1 = vec3<f32>(dot(_e113, _e114), dot(_e116, _e117), dot(_e119, _e120));
    } else {
        let _e123 = row0_2;
        let _e125 = (*position);
        let _e127 = row1_2;
        let _e129 = (*position);
        let _e131 = row2_2;
        let _e133 = (*position);
        transformed_1 = vec3<f32>(dot(_e123.xyz, _e125), dot(_e127.xyz, _e129), dot(_e131.xyz, _e133));
        let _e136 = transformed_1;
        let _e139 = unnamed.boneScaleAndRestPoseScale[0u];
        let _e142 = row0_2[3u];
        let _e144 = row1_2[3u];
        let _e146 = row2_2[3u];
        transformed_1 = ((_e136 * _e139) + vec3<f32>(_e142, _e144, _e146));
    }
    let _e149 = transformed_1;
    param_21 = _e149;
    let _e150 = placeBody_u0028_vf3_u003b((&param_21));
    return _e150;
}

fn skinWeightedNormal_u0028_vf3_u003b_vu4_u003b_vf4_u003b(normal_2: ptr<function, vec3<f32>>, joints: ptr<function, vec4<u32>>, weights: ptr<function, vec4<f32>>) -> vec3<f32> {
    var transformed_2: vec3<f32>;
    var k: u32;
    var row0_3: vec4<f32>;
    var row1_3: vec4<f32>;
    var row2_3: vec4<f32>;
    var param_22: u32;
    var param_23: vec4<f32>;
    var param_24: vec4<f32>;
    var param_25: vec4<f32>;
    var restScale_1: f32;
    var skinScale: f32;
    var lengthSquared: f32;

    transformed_2 = vec3<f32>(0f, 0f, 0f);
    k = 0u;
    loop {
        let _e81 = k;
        if (_e81 < 4u) {
            let _e83 = k;
            let _e85 = (*weights)[_e83];
            let _e87 = k;
            let _e89 = (*joints)[_e87];
            let _e92 = unnamed.palette[1u];
            if ((_e85 > 0f) && (_e89 < _e92)) {
                let _e95 = k;
                let _e97 = (*joints)[_e95];
                param_22 = _e97;
                loadBone_u0028_u1_u003b_vf4_u003b_vf4_u003b_vf4_u003b((&param_22), (&param_23), (&param_24), (&param_25));
                let _e98 = param_23;
                row0_3 = _e98;
                let _e99 = param_24;
                row1_3 = _e99;
                let _e100 = param_25;
                row2_3 = _e100;
                let _e101 = k;
                let _e103 = (*weights)[_e101];
                let _e104 = row0_3;
                let _e106 = (*normal_2);
                let _e108 = row1_3;
                let _e110 = (*normal_2);
                let _e112 = row2_3;
                let _e114 = (*normal_2);
                let _e118 = transformed_2;
                transformed_2 = (_e118 + (vec3<f32>(dot(_e104.xyz, _e106), dot(_e108.xyz, _e110), dot(_e112.xyz, _e114)) * _e103));
            }
            continue;
        } else {
            break;
        }
        continuing {
            let _e120 = k;
            k = (_e120 + bitcast<u32>(1i));
        }
    }
    let _e125 = unnamed.boneScaleAndRestPoseScale[1u];
    let _e129 = unnamed.boneScaleAndRestPoseScale[1u];
    restScale_1 = select(1f, _e129, (_e125 != 0f));
    let _e133 = unnamed.boneScaleAndRestPoseScale[0u];
    let _e135 = restScale_1;
    let _e138 = unnamed.boneScaleAndRestPoseScale[0u];
    skinScale = select(_e138, _e135, (_e133 == 1f));
    let _e140 = skinScale;
    let _e141 = transformed_2;
    transformed_2 = (_e141 / vec3(_e140));
    let _e145 = (*weights)[1u];
    if (_e145 > 0f) {
        let _e147 = transformed_2;
        let _e148 = transformed_2;
        lengthSquared = dot(_e147, _e148);
        let _e150 = lengthSquared;
        let _e152 = transformed_2;
        let _e153 = lengthSquared;
        let _e156 = transformed_2;
        transformed_2 = select(_e156, (_e152 * inverseSqrt(_e153)), vec3((_e150 > 0.000000000000000000000001f)));
    }
    let _e159 = transformed_2;
    return _e159;
}

fn skinWeightedPosition_u0028_vf3_u003b_vu4_u003b_vf4_u003b(position_1: ptr<function, vec3<f32>>, joints_1: ptr<function, vec4<u32>>, weights_1: ptr<function, vec4<f32>>) -> vec3<f32> {
    var bindPosition: vec4<f32>;
    var transformed_3: vec3<f32>;
    var k_1: u32;
    var row0_4: vec4<f32>;
    var row1_4: vec4<f32>;
    var row2_4: vec4<f32>;
    var param_26: u32;
    var param_27: vec4<f32>;
    var param_28: vec4<f32>;
    var param_29: vec4<f32>;
    var param_30: vec3<f32>;

    let _e80 = (*position_1);
    bindPosition = vec4<f32>(_e80.x, _e80.y, _e80.z, 1f);
    transformed_3 = vec3<f32>(0f, 0f, 0f);
    k_1 = 0u;
    loop {
        let _e85 = k_1;
        if (_e85 < 4u) {
            let _e87 = k_1;
            let _e89 = (*weights_1)[_e87];
            let _e91 = k_1;
            let _e93 = (*joints_1)[_e91];
            let _e96 = unnamed.palette[1u];
            if ((_e89 > 0f) && (_e93 < _e96)) {
                let _e99 = k_1;
                let _e101 = (*joints_1)[_e99];
                param_26 = _e101;
                loadBone_u0028_u1_u003b_vf4_u003b_vf4_u003b_vf4_u003b((&param_26), (&param_27), (&param_28), (&param_29));
                let _e102 = param_27;
                row0_4 = _e102;
                let _e103 = param_28;
                row1_4 = _e103;
                let _e104 = param_29;
                row2_4 = _e104;
                let _e105 = k_1;
                let _e107 = (*weights_1)[_e105];
                let _e108 = row0_4;
                let _e109 = bindPosition;
                let _e111 = row1_4;
                let _e112 = bindPosition;
                let _e114 = row2_4;
                let _e115 = bindPosition;
                let _e119 = transformed_3;
                transformed_3 = (_e119 + (vec3<f32>(dot(_e108, _e109), dot(_e111, _e112), dot(_e114, _e115)) * _e107));
            }
            continue;
        } else {
            break;
        }
        continuing {
            let _e121 = k_1;
            k_1 = (_e121 + bitcast<u32>(1i));
        }
    }
    let _e124 = transformed_3;
    param_30 = _e124;
    let _e125 = placeBody_u0028_vf3_u003b((&param_30));
    return _e125;
}

fn u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf3_u002d_vf2_u002d_vf4_u002d_i1_u002d_i1_u002d_vu4_u002d_vf4_u002d_vf41_u003b(input: ptr<function, VSInput>) -> VSOutput {
    var skinnedPosition: vec3<f32>;
    var param_31: vec3<f32>;
    var param_32: vec4<u32>;
    var param_33: vec4<f32>;
    var skinnedNormal: vec3<f32>;
    var param_34: vec3<f32>;
    var param_35: vec4<u32>;
    var param_36: vec4<f32>;
    var param_37: vec3<f32>;
    var param_38: i32;
    var param_39: vec3<f32>;
    var param_40: i32;
    var output: VSOutput;
    var param_41: vec2<f32>;
    var param_42: vec3<f32>;
    var luminosity: f32;
    var param_43: f32;
    var param_44: vec3<f32>;
    var param_45: f32;
    var range_1: f32;
    var position_2: vec4<f32>;
    var normalMapped: bool;
    var skinnedTangent: vec3<f32>;
    var param_46: vec3<f32>;
    var param_47: vec4<u32>;
    var param_48: vec4<f32>;

    let _e95 = (*input).weights[0u];
    if (_e95 > 0f) {
        let _e98 = (*input).pos;
        param_31 = _e98;
        let _e100 = (*input).joints;
        param_32 = _e100;
        let _e102 = (*input).weights;
        param_33 = _e102;
        let _e103 = skinWeightedPosition_u0028_vf3_u003b_vu4_u003b_vf4_u003b((&param_31), (&param_32), (&param_33));
        skinnedPosition = _e103;
        let _e105 = (*input).normal;
        param_34 = _e105;
        let _e107 = (*input).joints;
        param_35 = _e107;
        let _e109 = (*input).weights;
        param_36 = _e109;
        let _e110 = skinWeightedNormal_u0028_vf3_u003b_vu4_u003b_vf4_u003b((&param_34), (&param_35), (&param_36));
        skinnedNormal = _e110;
    } else {
        let _e112 = (*input).pos;
        param_37 = _e112;
        let _e114 = (*input).positionBoneIndex;
        param_38 = _e114;
        let _e115 = transformPosition_u0028_vf3_u003b_i1_u003b((&param_37), (&param_38));
        skinnedPosition = _e115;
        let _e117 = (*input).normal;
        param_39 = _e117;
        let _e119 = (*input).normalBoneIndex;
        param_40 = _e119;
        let _e120 = transformNormal_u0028_vf3_u003b_i1_u003b((&param_39), (&param_40));
        skinnedNormal = _e120;
    }
    let _e121 = skinnedPosition;
    let _e127 = unnamed.mvp;
    output.pos = (vec4<f32>(_e121.x, _e121.y, _e121.z, 1f) * transpose(_e127));
    let _e132 = (*input).uv;
    param_41 = _e132;
    let _e133 = skinnedNormal;
    param_42 = _e133;
    let _e134 = getTextureCoordinates_u0028_vf2_u003b_vf3_u003b((&param_41), (&param_42));
    output.uv = _e134;
    let _e137 = (*input).color;
    output.color = _e137;
    let _e141 = unnamed.palette[3u];
    if (_e141 == 1u) {
        let _e143 = skinnedNormal;
        let _e145 = unnamed.lightDirection;
        luminosity = max(((dot(_e143, _e145.xyz) * 0.8f) + 0.4f), 0.2f);
        let _e152 = output.color;
        let _e154 = luminosity;
        let _e158 = clamp((_e152.xyz * _e154), vec3(0f), vec3(1f));
        output.color[0u] = _e158.x;
        output.color[1u] = _e158.y;
        output.color[2u] = _e158.z;
        let _e170 = unnamed.lightDirection[3u];
        param_43 = _e170;
        let _e171 = RollsOffHighlight_u0028_f1_u003b((&param_43));
        if _e171 {
            let _e173 = (*input).color;
            let _e175 = luminosity;
            param_44 = (_e173.xyz * _e175);
            let _e179 = unnamed.lightDirection[3u];
            param_45 = _e179;
            let _e180 = RollOffHighlight_u0028_vf3_u003b_f1_u003b((&param_44), (&param_45));
            output.color[0u] = _e180.x;
            output.color[1u] = _e180.y;
            output.color[2u] = _e180.z;
        }
    }
    let _e192 = unnamed.fogParameters[1u];
    let _e195 = unnamed.fogParameters[0u];
    range_1 = (_e192 - _e195);
    let _e197 = range_1;
    let _e201 = unnamed.fogParameters[1u];
    let _e204 = output.pos[3u];
    let _e207 = range_1;
    output.fogFactor = select(1f, clamp(((_e201 - abs(_e204)) / _e207), 0f, 1f), (_e197 > 0.001f));
    let _e214 = output.pos[3u];
    output.eyeDepth = abs(_e214);
    let _e217 = skinnedNormal;
    output.normal = _e217;
    let _e220 = unnamed.eyePosition;
    let _e222 = skinnedPosition;
    output.viewVector = (_e220.xyz - _e222);
    let _e226 = unnamed.lightDirection;
    output.lightDirection = _e226.xyz;
    let _e230 = unnamed.surfaceMaterial;
    output.surfaceMaterial = _e230;
    let _e232 = skinnedPosition;
    position_2 = vec4<f32>(_e232.x, _e232.y, _e232.z, 1f);
    let _e239 = unnamed.vertexToWorldRows[0i];
    let _e240 = position_2;
    let _e244 = unnamed.vertexToWorldRows[1i];
    let _e245 = position_2;
    let _e249 = unnamed.vertexToWorldRows[2i];
    let _e250 = position_2;
    let _e254 = unnamed.palette[3u];
    output.worldPositionAndDynamicLights = vec4<f32>(dot(_e239, _e240), dot(_e244, _e245), dot(_e249, _e250), select(0f, 1f, (_e254 == 3u)));
    let _e261 = unnamed.vertexToWorldRows[0i];
    let _e263 = skinnedNormal;
    let _e267 = unnamed.vertexToWorldRows[1i];
    let _e269 = skinnedNormal;
    let _e273 = unnamed.vertexToWorldRows[2i];
    let _e275 = skinnedNormal;
    output.worldNormal = vec3<f32>(dot(_e261.xyz, _e263), dot(_e267.xyz, _e269), dot(_e273.xyz, _e275));
    let _e281 = unnamed.palette[3u];
    let _e285 = (*input).weights[0u];
    let _e290 = (*input).tangent[3u];
    let _e295 = unnamed.textureCoordinateParameters[3u];
    normalMapped = ((((_e281 >= 2u) && (_e285 > 0f)) && (_e290 != 0f)) && (_e295 != 0f));
    skinnedTangent = vec3<f32>(0f, 0f, 0f);
    let _e298 = normalMapped;
    if _e298 {
        let _e300 = (*input).tangent;
        param_46 = _e300.xyz;
        let _e303 = (*input).joints;
        param_47 = _e303;
        let _e305 = (*input).weights;
        param_48 = _e305;
        let _e306 = skinWeightedNormal_u0028_vf3_u003b_vu4_u003b_vf4_u003b((&param_46), (&param_47), (&param_48));
        skinnedTangent = _e306;
    }
    let _e307 = skinnedTangent;
    let _e308 = normalMapped;
    let _e311 = (*input).tangent[3u];
    output.tangent = vec4<f32>(_e307.x, _e307.y, _e307.z, select(0f, sign(_e311), _e308));
    let _e321 = unnamed.vertexToWorldRows[0i];
    let _e323 = skinnedTangent;
    let _e327 = unnamed.vertexToWorldRows[1i];
    let _e329 = skinnedTangent;
    let _e333 = unnamed.vertexToWorldRows[2i];
    let _e335 = skinnedTangent;
    let _e337 = normalMapped;
    let _e340 = unnamed.textureCoordinateParameters[3u];
    output.worldTangentAndNormalMapScale = vec4<f32>(dot(_e321.xyz, _e323), dot(_e327.xyz, _e329), dot(_e333.xyz, _e335), select(0f, _e340, _e337));
    let _e344 = output;
    return _e344;
}

fn main_1() {
    var input_1: VSInput;
    var flattenTemp: VSOutput;
    var param_49: VSInput;

    let _e69 = input_u002e_pos_1;
    input_1.pos = _e69;
    let _e71 = input_u002e_normal_1;
    input_1.normal = _e71;
    let _e73 = input_u002e_uv_1;
    input_1.uv = _e73;
    let _e75 = input_u002e_color_1;
    input_1.color = _e75;
    let _e77 = input_u002e_positionBoneIndex_1;
    input_1.positionBoneIndex = _e77;
    let _e79 = input_u002e_normalBoneIndex_1;
    input_1.normalBoneIndex = _e79;
    let _e81 = input_u002e_joints_1;
    input_1.joints = _e81;
    let _e83 = input_u002e_weights_1;
    input_1.weights = _e83;
    let _e85 = input_u002e_tangent_1;
    input_1.tangent = _e85;
    let _e87 = input_1;
    param_49 = _e87;
    let _e88 = u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf3_u002d_vf2_u002d_vf4_u002d_i1_u002d_i1_u002d_vu4_u002d_vf4_u002d_vf41_u003b((&param_49));
    flattenTemp = _e88;
    let _e90 = flattenTemp.pos;
    u0040_entryPointOutput_u002e_pos = _e90;
    let _e92 = flattenTemp.uv;
    u0040_entryPointOutput_u002e_uv = _e92;
    let _e94 = flattenTemp.color;
    u0040_entryPointOutput_u002e_color = _e94;
    let _e96 = flattenTemp.fogFactor;
    u0040_entryPointOutput_u002e_fogFactor = _e96;
    let _e98 = flattenTemp.eyeDepth;
    u0040_entryPointOutput_u002e_eyeDepth = _e98;
    let _e100 = flattenTemp.normal;
    u0040_entryPointOutput_u002e_normal = _e100;
    let _e102 = flattenTemp.viewVector;
    u0040_entryPointOutput_u002e_viewVector = _e102;
    let _e104 = flattenTemp.lightDirection;
    u0040_entryPointOutput_u002e_lightDirection = _e104;
    let _e106 = flattenTemp.worldPositionAndDynamicLights;
    u0040_entryPointOutput_u002e_worldPositionAndDynamicLights = _e106;
    let _e108 = flattenTemp.worldNormal;
    u0040_entryPointOutput_u002e_worldNormal = _e108;
    let _e110 = flattenTemp.tangent;
    u0040_entryPointOutput_u002e_tangent = _e110;
    let _e112 = flattenTemp.worldTangentAndNormalMapScale;
    u0040_entryPointOutput_u002e_worldTangentAndNormalMapScale = _e112;
    let _e114 = flattenTemp.surfaceMaterial;
    u0040_entryPointOutput_u002e_surfaceMaterial = _e114;
    return;
}

@vertex 
fn main(@location(0) input_u002e_pos: vec3<f32>, @location(1) input_u002e_normal: vec3<f32>, @location(2) input_u002e_uv: vec2<f32>, @location(3) input_u002e_color: vec4<f32>, @location(4) input_u002e_positionBoneIndex: i32, @location(5) input_u002e_normalBoneIndex: i32, @location(6) input_u002e_joints: vec4<u32>, @location(7) input_u002e_weights: vec4<f32>, @location(8) input_u002e_tangent: vec4<f32>) -> VertexOutput {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_normal_1 = input_u002e_normal;
    input_u002e_uv_1 = input_u002e_uv;
    input_u002e_color_1 = input_u002e_color;
    input_u002e_positionBoneIndex_1 = input_u002e_positionBoneIndex;
    input_u002e_normalBoneIndex_1 = input_u002e_normalBoneIndex;
    input_u002e_joints_1 = input_u002e_joints;
    input_u002e_weights_1 = input_u002e_weights;
    input_u002e_tangent_1 = input_u002e_tangent;
    main_1();
    let _e31 = u0040_entryPointOutput_u002e_pos;
    let _e32 = u0040_entryPointOutput_u002e_uv;
    let _e33 = u0040_entryPointOutput_u002e_color;
    let _e34 = u0040_entryPointOutput_u002e_fogFactor;
    let _e35 = u0040_entryPointOutput_u002e_eyeDepth;
    let _e36 = u0040_entryPointOutput_u002e_normal;
    let _e37 = u0040_entryPointOutput_u002e_viewVector;
    let _e38 = u0040_entryPointOutput_u002e_lightDirection;
    let _e39 = u0040_entryPointOutput_u002e_worldPositionAndDynamicLights;
    let _e40 = u0040_entryPointOutput_u002e_worldNormal;
    let _e41 = u0040_entryPointOutput_u002e_tangent;
    let _e42 = u0040_entryPointOutput_u002e_worldTangentAndNormalMapScale;
    let _e43 = u0040_entryPointOutput_u002e_surfaceMaterial;
    return VertexOutput(_e31, _e32, _e33, _e34, _e35, _e36, _e37, _e38, _e39, _e40, _e41, _e42, _e43);
}
