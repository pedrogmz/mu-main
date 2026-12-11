struct VSInput {
    pos: vec3<f32>,
    color: vec4<f32>,
    positionBoneIndex: i32,
    joints: vec4<u32>,
    weights: vec4<f32>,
}

struct VSOutput {
    pos: vec4<f32>,
    uv: vec2<f32>,
    color: vec4<f32>,
    fogFactor: f32,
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
}

struct Shadow {
    shadowOrigin: vec4<f32>,
    shadowProjection: vec4<f32>,
}

struct VertexOutput {
    @builtin(position) member: vec4<f32>,
    @location(0) member_1: vec2<f32>,
    @location(1) member_2: vec4<f32>,
    @location(2) member_3: f32,
}

@group(1) @binding(0) 
var<uniform> unnamed: Skinning;
@group(1) @binding(1) 
var<uniform> unnamed_1: Shadow;
@group(0) @binding(0) 
var boneTexels: texture_2d<u32>;
@group(0) @binding(2) 
var terrainTexels: texture_2d<u32>;
var<private> input_u002e_pos_1: vec3<f32>;
var<private> input_u002e_color_1: vec4<f32>;
var<private> input_u002e_positionBoneIndex_1: i32;
var<private> input_u002e_joints_1: vec4<u32>;
var<private> input_u002e_weights_1: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_pos: vec4<f32> = vec4<f32>(0f, 0f, 0f, 1f);
var<private> u0040_entryPointOutput_u002e_uv: vec2<f32>;
var<private> u0040_entryPointOutput_u002e_color: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_fogFactor: f32;
@group(0) @binding(1) 
var boneTexelSampler: sampler;
@group(0) @binding(3) 
var terrainTexelSampler: sampler;

fn clipPosition_u0028_vf3_u003b(position: ptr<function, vec3<f32>>) -> vec4<f32> {
    let _e40 = (*position);
    let _e46 = unnamed.mvp;
    return (vec4<f32>(_e40.x, _e40.y, _e40.z, 1f) * transpose(_e46));
}

fn WebTierTexel_u0028_u1_u003b_u1_u003b(index: ptr<function, u32>, width: ptr<function, u32>) -> vec3<i32> {
    let _e41 = (*index);
    let _e42 = (*width);
    let _e45 = (*index);
    let _e46 = (*width);
    return vec3<i32>(bitcast<i32>((_e41 % _e42)), bitcast<i32>((_e45 / _e46)), 0i);
}

fn loadTerrainWord_u0028_u1_u003b(word: ptr<function, u32>) -> u32 {
    var param: u32;
    var param_1: u32;
    var param_2: u32;
    var param_3: u32;

    let _e44 = (*word);
    param = _e44;
    param_1 = 256u;
    let _e45 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param), (&param_1));
    let _e47 = (*word);
    param_2 = _e47;
    param_3 = 256u;
    let _e48 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param_2), (&param_3));
    let _e50 = textureLoad(terrainTexels, _e45.xy, _e48.z);
    return _e50.x;
}

fn terrainCornerHeight_u0028_i1_u003b_i1_u003b(x: ptr<function, i32>, y: ptr<function, i32>) -> f32 {
    var param_4: u32;

    let _e42 = (*y);
    let _e46 = (*x);
    param_4 = ((bitcast<u32>((_e42 & 255i)) * 256u) + bitcast<u32>((_e46 & 255i)));
    let _e50 = loadTerrainWord_u0028_u1_u003b((&param_4));
    return bitcast<f32>(_e50);
}

fn terrainHeight_u0028_f1_u003b_f1_u003b(x_1: ptr<function, f32>, y_1: ptr<function, f32>) -> f32 {
    var xi: i32;
    var yi: i32;
    var index_1: u32;
    var param_5: u32;
    var xd: f32;
    var yd: f32;
    var h1_: f32;
    var param_6: i32;
    var param_7: i32;
    var h2_: f32;
    var param_8: i32;
    var param_9: i32;
    var h3_: f32;
    var param_10: i32;
    var param_11: i32;
    var h4_: f32;
    var param_12: i32;
    var param_13: i32;
    var left: f32;
    var right: f32;

    let _e63 = unnamed_1.shadowProjection[2u];
    let _e65 = (*x_1);
    let _e68 = (*y_1);
    if (((_e63 == 0f) || (_e65 < 0f)) || (_e68 < 0f)) {
        return 0f;
    }
    let _e71 = (*x_1);
    (*x_1) = (_e71 / 100f);
    let _e73 = (*y_1);
    (*y_1) = (_e73 / 100f);
    let _e75 = (*x_1);
    xi = i32(_e75);
    let _e77 = (*y_1);
    yi = i32(_e77);
    let _e79 = yi;
    let _e81 = xi;
    index_1 = bitcast<u32>(((_e79 * 256i) + _e81));
    let _e84 = index_1;
    let _e86 = index_1;
    param_5 = (65536u + (_e86 >> bitcast<u32>(5i)));
    let _e90 = loadTerrainWord_u0028_u1_u003b((&param_5));
    let _e91 = index_1;
    if ((_e84 >= 65536u) || (((_e90 >> bitcast<u32>((_e91 & 31u))) & 1u) != 0u)) {
        let _e100 = unnamed_1.shadowOrigin[3u];
        return _e100;
    }
    let _e101 = (*x_1);
    let _e102 = xi;
    xd = (_e101 - f32(_e102));
    let _e105 = (*y_1);
    let _e106 = yi;
    yd = (_e105 - f32(_e106));
    let _e109 = xi;
    param_6 = _e109;
    let _e110 = yi;
    param_7 = _e110;
    let _e111 = terrainCornerHeight_u0028_i1_u003b_i1_u003b((&param_6), (&param_7));
    h1_ = _e111;
    let _e112 = yi;
    let _e114 = xi;
    param_8 = _e114;
    param_9 = (_e112 + 1i);
    let _e115 = terrainCornerHeight_u0028_i1_u003b_i1_u003b((&param_8), (&param_9));
    h2_ = _e115;
    let _e116 = xi;
    param_10 = (_e116 + 1i);
    let _e118 = yi;
    param_11 = _e118;
    let _e119 = terrainCornerHeight_u0028_i1_u003b_i1_u003b((&param_10), (&param_11));
    h3_ = _e119;
    let _e120 = xi;
    let _e122 = yi;
    param_12 = (_e120 + 1i);
    param_13 = (_e122 + 1i);
    let _e124 = terrainCornerHeight_u0028_i1_u003b_i1_u003b((&param_12), (&param_13));
    h4_ = _e124;
    let _e125 = h1_;
    let _e126 = h2_;
    let _e127 = h1_;
    let _e129 = yd;
    left = (_e125 + ((_e126 - _e127) * _e129));
    let _e132 = h3_;
    let _e133 = h4_;
    let _e134 = h3_;
    let _e136 = yd;
    right = (_e132 + ((_e133 - _e134) * _e136));
    let _e139 = left;
    let _e140 = right;
    let _e141 = left;
    let _e143 = xd;
    return (_e139 + ((_e140 - _e141) * _e143));
}

fn shearShadow_u0028_vf3_u003b(position_1: ptr<function, vec3<f32>>) -> vec3<f32> {
    var relative: vec3<f32>;
    var axis: vec2<f32>;
    var along: f32;

    let _e43 = (*position_1);
    let _e45 = unnamed_1.shadowOrigin;
    relative = (_e43 - _e45.xyz);
    let _e50 = unnamed_1.shadowProjection[3u];
    let _e54 = unnamed_1.shadowProjection[3u];
    axis = vec2<f32>(cos(_e50), sin(_e54));
    let _e57 = relative;
    let _e59 = axis;
    along = dot(_e57.xy, _e59);
    let _e61 = axis;
    let _e63 = relative[2u];
    let _e64 = along;
    let _e67 = unnamed_1.shadowProjection[0u];
    let _e71 = relative[2u];
    let _e74 = unnamed_1.shadowProjection[1u];
    let _e78 = relative;
    let _e80 = (_e78.xy + (_e61 * ((_e63 * (_e64 + _e67)) / (_e71 - _e74))));
    relative[0u] = _e80.x;
    relative[1u] = _e80.y;
    let _e85 = relative;
    let _e87 = unnamed_1.shadowOrigin;
    return (_e85 + _e87.xyz);
}

fn loadBoneRow_u0028_u1_u003b(row: ptr<function, u32>) -> vec4<f32> {
    var param_14: u32;
    var param_15: u32;
    var param_16: u32;
    var param_17: u32;

    let _e44 = (*row);
    param_14 = _e44;
    param_15 = 1024u;
    let _e45 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param_14), (&param_15));
    let _e47 = (*row);
    param_16 = _e47;
    param_17 = 1024u;
    let _e48 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param_16), (&param_17));
    let _e50 = textureLoad(boneTexels, _e45.xy, _e48.z);
    return bitcast<vec4<f32>>(_e50);
}

fn transformPosition_u0028_vf3_u003b_i1_u003b(position_2: ptr<function, vec3<f32>>, boneIndex: ptr<function, i32>) -> vec3<f32> {
    var row_1: u32;
    var row0_: vec4<f32>;
    var param_18: u32;
    var row1_: vec4<f32>;
    var param_19: u32;
    var row2_: vec4<f32>;
    var param_20: u32;
    var restScale: f32;
    var restPosition: vec4<f32>;
    var transformed: vec3<f32>;

    let _e51 = (*boneIndex);
    let _e53 = (*boneIndex);
    let _e56 = unnamed.palette[1u];
    if ((_e51 < 0i) || (_e53 >= bitcast<i32>(_e56))) {
        let _e60 = (*position_2);
        return _e60;
    }
    let _e63 = unnamed.palette[0u];
    let _e64 = (*boneIndex);
    row_1 = (_e63 + (bitcast<u32>(_e64) * 3u));
    let _e68 = row_1;
    param_18 = _e68;
    let _e69 = loadBoneRow_u0028_u1_u003b((&param_18));
    row0_ = _e69;
    let _e70 = row_1;
    param_19 = (_e70 + 1u);
    let _e72 = loadBoneRow_u0028_u1_u003b((&param_19));
    row1_ = _e72;
    let _e73 = row_1;
    param_20 = (_e73 + 2u);
    let _e75 = loadBoneRow_u0028_u1_u003b((&param_20));
    row2_ = _e75;
    let _e78 = unnamed.boneScaleAndRestPoseScale[0u];
    if (_e78 == 1f) {
        let _e82 = unnamed.boneScaleAndRestPoseScale[1u];
        let _e86 = unnamed.boneScaleAndRestPoseScale[1u];
        restScale = select(1f, _e86, (_e82 != 0f));
        let _e88 = (*position_2);
        let _e89 = restScale;
        let _e90 = (_e88 * _e89);
        restPosition = vec4<f32>(_e90.x, _e90.y, _e90.z, 1f);
        let _e95 = row0_;
        let _e96 = restPosition;
        let _e98 = row1_;
        let _e99 = restPosition;
        let _e101 = row2_;
        let _e102 = restPosition;
        transformed = vec3<f32>(dot(_e95, _e96), dot(_e98, _e99), dot(_e101, _e102));
    } else {
        let _e105 = row0_;
        let _e107 = (*position_2);
        let _e109 = row1_;
        let _e111 = (*position_2);
        let _e113 = row2_;
        let _e115 = (*position_2);
        transformed = vec3<f32>(dot(_e105.xyz, _e107), dot(_e109.xyz, _e111), dot(_e113.xyz, _e115));
        let _e118 = transformed;
        let _e121 = unnamed.boneScaleAndRestPoseScale[0u];
        let _e124 = row0_[3u];
        let _e126 = row1_[3u];
        let _e128 = row2_[3u];
        transformed = ((_e118 * _e121) + vec3<f32>(_e124, _e126, _e128));
    }
    let _e133 = unnamed.palette[2u];
    if (_e133 != 0u) {
        let _e136 = unnamed.bodyOriginAndScale;
        let _e138 = transformed;
        let _e141 = unnamed.bodyOriginAndScale[3u];
        transformed = (_e136.xyz + (_e138 * _e141));
    }
    let _e144 = transformed;
    return _e144;
}

fn skinWeightedPosition_u0028_vf3_u003b_vu4_u003b_vf4_u003b(position_3: ptr<function, vec3<f32>>, joints: ptr<function, vec4<u32>>, weights: ptr<function, vec4<f32>>) -> vec3<f32> {
    var bindPosition: vec4<f32>;
    var transformed_1: vec3<f32>;
    var k: u32;
    var row_2: u32;
    var param_21: u32;
    var param_22: u32;
    var param_23: u32;

    let _e49 = (*position_3);
    bindPosition = vec4<f32>(_e49.x, _e49.y, _e49.z, 1f);
    transformed_1 = vec3<f32>(0f, 0f, 0f);
    k = 0u;
    loop {
        let _e54 = k;
        if (_e54 < 4u) {
            let _e56 = k;
            let _e58 = (*weights)[_e56];
            let _e60 = k;
            let _e62 = (*joints)[_e60];
            let _e65 = unnamed.palette[1u];
            if ((_e58 > 0f) && (_e62 < _e65)) {
                let _e70 = unnamed.palette[0u];
                let _e71 = k;
                let _e73 = (*joints)[_e71];
                row_2 = (_e70 + (_e73 * 3u));
                let _e76 = k;
                let _e78 = (*weights)[_e76];
                let _e79 = row_2;
                param_21 = _e79;
                let _e80 = loadBoneRow_u0028_u1_u003b((&param_21));
                let _e81 = bindPosition;
                let _e83 = row_2;
                param_22 = (_e83 + 1u);
                let _e85 = loadBoneRow_u0028_u1_u003b((&param_22));
                let _e86 = bindPosition;
                let _e88 = row_2;
                param_23 = (_e88 + 2u);
                let _e90 = loadBoneRow_u0028_u1_u003b((&param_23));
                let _e91 = bindPosition;
                let _e95 = transformed_1;
                transformed_1 = (_e95 + (vec3<f32>(dot(_e80, _e81), dot(_e85, _e86), dot(_e90, _e91)) * _e78));
            }
            continue;
        } else {
            break;
        }
        continuing {
            let _e97 = k;
            k = (_e97 + bitcast<u32>(1i));
        }
    }
    let _e102 = unnamed.palette[2u];
    if (_e102 != 0u) {
        let _e105 = unnamed.bodyOriginAndScale;
        let _e107 = transformed_1;
        let _e110 = unnamed.bodyOriginAndScale[3u];
        transformed_1 = (_e105.xyz + (_e107 * _e110));
    }
    let _e113 = transformed_1;
    return _e113;
}

fn skinnedPosition_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf4_u002d_i1_u002d_vu4_u002d_vf41_u003b(input: ptr<function, VSInput>) -> vec3<f32> {
    var param_24: vec3<f32>;
    var param_25: vec4<u32>;
    var param_26: vec4<f32>;
    var param_27: vec3<f32>;
    var param_28: i32;

    let _e47 = (*input).weights[0u];
    if (_e47 > 0f) {
        let _e50 = (*input).pos;
        param_24 = _e50;
        let _e52 = (*input).joints;
        param_25 = _e52;
        let _e54 = (*input).weights;
        param_26 = _e54;
        let _e55 = skinWeightedPosition_u0028_vf3_u003b_vu4_u003b_vf4_u003b((&param_24), (&param_25), (&param_26));
        return _e55;
    }
    let _e57 = (*input).pos;
    param_27 = _e57;
    let _e59 = (*input).positionBoneIndex;
    param_28 = _e59;
    let _e60 = transformPosition_u0028_vf3_u003b_i1_u003b((&param_27), (&param_28));
    return _e60;
}

fn u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf4_u002d_i1_u002d_vu4_u002d_vf41_u003b(input_1: ptr<function, VSInput>) -> VSOutput {
    var position_4: vec3<f32>;
    var param_29: VSInput;
    var param_30: vec3<f32>;
    var param_31: f32;
    var param_32: f32;
    var output: VSOutput;
    var param_33: vec3<f32>;
    var range: f32;

    let _e48 = (*input_1);
    param_29 = _e48;
    let _e49 = skinnedPosition_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf4_u002d_i1_u002d_vu4_u002d_vf41_u003b((&param_29));
    param_30 = _e49;
    let _e50 = shearShadow_u0028_vf3_u003b((&param_30));
    position_4 = _e50;
    let _e52 = position_4[0u];
    param_31 = _e52;
    let _e54 = position_4[1u];
    param_32 = _e54;
    let _e55 = terrainHeight_u0028_f1_u003b_f1_u003b((&param_31), (&param_32));
    position_4[2u] = (_e55 + 5f);
    let _e58 = position_4;
    param_33 = _e58;
    let _e59 = clipPosition_u0028_vf3_u003b((&param_33));
    output.pos = _e59;
    output.uv = vec2<f32>(0f, 0f);
    let _e63 = (*input_1).color;
    output.color = _e63;
    let _e67 = unnamed.fogParameters[1u];
    let _e70 = unnamed.fogParameters[0u];
    range = (_e67 - _e70);
    let _e72 = range;
    let _e76 = unnamed.fogParameters[1u];
    let _e79 = output.pos[3u];
    let _e82 = range;
    output.fogFactor = select(1f, clamp(((_e76 - abs(_e79)) / _e82), 0f, 1f), (_e72 > 0.001f));
    let _e87 = output;
    return _e87;
}

fn main_1() {
    var input_2: VSInput;
    var flattenTemp: VSOutput;
    var param_34: VSInput;

    let _e42 = input_u002e_pos_1;
    input_2.pos = _e42;
    let _e44 = input_u002e_color_1;
    input_2.color = _e44;
    let _e46 = input_u002e_positionBoneIndex_1;
    input_2.positionBoneIndex = _e46;
    let _e48 = input_u002e_joints_1;
    input_2.joints = _e48;
    let _e50 = input_u002e_weights_1;
    input_2.weights = _e50;
    let _e52 = input_2;
    param_34 = _e52;
    let _e53 = u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf4_u002d_i1_u002d_vu4_u002d_vf41_u003b((&param_34));
    flattenTemp = _e53;
    let _e55 = flattenTemp.pos;
    u0040_entryPointOutput_u002e_pos = _e55;
    let _e57 = flattenTemp.uv;
    u0040_entryPointOutput_u002e_uv = _e57;
    let _e59 = flattenTemp.color;
    u0040_entryPointOutput_u002e_color = _e59;
    let _e61 = flattenTemp.fogFactor;
    u0040_entryPointOutput_u002e_fogFactor = _e61;
    return;
}

@vertex 
fn main(@location(0) input_u002e_pos: vec3<f32>, @location(3) input_u002e_color: vec4<f32>, @location(4) input_u002e_positionBoneIndex: i32, @location(6) input_u002e_joints: vec4<u32>, @location(7) input_u002e_weights: vec4<f32>) -> VertexOutput {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_color_1 = input_u002e_color;
    input_u002e_positionBoneIndex_1 = input_u002e_positionBoneIndex;
    input_u002e_joints_1 = input_u002e_joints;
    input_u002e_weights_1 = input_u002e_weights;
    main_1();
    let _e14 = u0040_entryPointOutput_u002e_pos;
    let _e15 = u0040_entryPointOutput_u002e_uv;
    let _e16 = u0040_entryPointOutput_u002e_color;
    let _e17 = u0040_entryPointOutput_u002e_fogFactor;
    return VertexOutput(_e14, _e15, _e16, _e17);
}
