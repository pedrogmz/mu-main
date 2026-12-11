struct VSInput {
    pos: vec3<f32>,
    color: vec4<f32>,
    positionBoneIndex: i32,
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
var<private> u0040_entryPointOutput_u002e_pos: vec4<f32> = vec4<f32>(0f, 0f, 0f, 1f);
var<private> u0040_entryPointOutput_u002e_uv: vec2<f32>;
var<private> u0040_entryPointOutput_u002e_color: vec4<f32>;
var<private> u0040_entryPointOutput_u002e_fogFactor: f32;
@group(0) @binding(1) 
var boneTexelSampler: sampler;
@group(0) @binding(3) 
var terrainTexelSampler: sampler;

fn clipPosition_u0028_vf3_u003b(position: ptr<function, vec3<f32>>) -> vec4<f32> {
    let _e35 = (*position);
    let _e41 = unnamed.mvp;
    return (vec4<f32>(_e35.x, _e35.y, _e35.z, 1f) * transpose(_e41));
}

fn WebTierTexel_u0028_u1_u003b_u1_u003b(index: ptr<function, u32>, width: ptr<function, u32>) -> vec3<i32> {
    let _e36 = (*index);
    let _e37 = (*width);
    let _e40 = (*index);
    let _e41 = (*width);
    return vec3<i32>(bitcast<i32>((_e36 % _e37)), bitcast<i32>((_e40 / _e41)), 0i);
}

fn loadTerrainWord_u0028_u1_u003b(word: ptr<function, u32>) -> u32 {
    var param: u32;
    var param_1: u32;
    var param_2: u32;
    var param_3: u32;

    let _e39 = (*word);
    param = _e39;
    param_1 = 256u;
    let _e40 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param), (&param_1));
    let _e42 = (*word);
    param_2 = _e42;
    param_3 = 256u;
    let _e43 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param_2), (&param_3));
    let _e45 = textureLoad(terrainTexels, _e40.xy, _e43.z);
    return _e45.x;
}

fn terrainCornerHeight_u0028_i1_u003b_i1_u003b(x: ptr<function, i32>, y: ptr<function, i32>) -> f32 {
    var param_4: u32;

    let _e37 = (*y);
    let _e41 = (*x);
    param_4 = ((bitcast<u32>((_e37 & 255i)) * 256u) + bitcast<u32>((_e41 & 255i)));
    let _e45 = loadTerrainWord_u0028_u1_u003b((&param_4));
    return bitcast<f32>(_e45);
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

    let _e58 = unnamed_1.shadowProjection[2u];
    let _e60 = (*x_1);
    let _e63 = (*y_1);
    if (((_e58 == 0f) || (_e60 < 0f)) || (_e63 < 0f)) {
        return 0f;
    }
    let _e66 = (*x_1);
    (*x_1) = (_e66 / 100f);
    let _e68 = (*y_1);
    (*y_1) = (_e68 / 100f);
    let _e70 = (*x_1);
    xi = i32(_e70);
    let _e72 = (*y_1);
    yi = i32(_e72);
    let _e74 = yi;
    let _e76 = xi;
    index_1 = bitcast<u32>(((_e74 * 256i) + _e76));
    let _e79 = index_1;
    let _e81 = index_1;
    param_5 = (65536u + (_e81 >> bitcast<u32>(5i)));
    let _e85 = loadTerrainWord_u0028_u1_u003b((&param_5));
    let _e86 = index_1;
    if ((_e79 >= 65536u) || (((_e85 >> bitcast<u32>((_e86 & 31u))) & 1u) != 0u)) {
        let _e95 = unnamed_1.shadowOrigin[3u];
        return _e95;
    }
    let _e96 = (*x_1);
    let _e97 = xi;
    xd = (_e96 - f32(_e97));
    let _e100 = (*y_1);
    let _e101 = yi;
    yd = (_e100 - f32(_e101));
    let _e104 = xi;
    param_6 = _e104;
    let _e105 = yi;
    param_7 = _e105;
    let _e106 = terrainCornerHeight_u0028_i1_u003b_i1_u003b((&param_6), (&param_7));
    h1_ = _e106;
    let _e107 = yi;
    let _e109 = xi;
    param_8 = _e109;
    param_9 = (_e107 + 1i);
    let _e110 = terrainCornerHeight_u0028_i1_u003b_i1_u003b((&param_8), (&param_9));
    h2_ = _e110;
    let _e111 = xi;
    param_10 = (_e111 + 1i);
    let _e113 = yi;
    param_11 = _e113;
    let _e114 = terrainCornerHeight_u0028_i1_u003b_i1_u003b((&param_10), (&param_11));
    h3_ = _e114;
    let _e115 = xi;
    let _e117 = yi;
    param_12 = (_e115 + 1i);
    param_13 = (_e117 + 1i);
    let _e119 = terrainCornerHeight_u0028_i1_u003b_i1_u003b((&param_12), (&param_13));
    h4_ = _e119;
    let _e120 = h1_;
    let _e121 = h2_;
    let _e122 = h1_;
    let _e124 = yd;
    left = (_e120 + ((_e121 - _e122) * _e124));
    let _e127 = h3_;
    let _e128 = h4_;
    let _e129 = h3_;
    let _e131 = yd;
    right = (_e127 + ((_e128 - _e129) * _e131));
    let _e134 = left;
    let _e135 = right;
    let _e136 = left;
    let _e138 = xd;
    return (_e134 + ((_e135 - _e136) * _e138));
}

fn shearShadow_u0028_vf3_u003b(position_1: ptr<function, vec3<f32>>) -> vec3<f32> {
    var relative: vec3<f32>;
    var axis: vec2<f32>;
    var along: f32;

    let _e38 = (*position_1);
    let _e40 = unnamed_1.shadowOrigin;
    relative = (_e38 - _e40.xyz);
    let _e45 = unnamed_1.shadowProjection[3u];
    let _e49 = unnamed_1.shadowProjection[3u];
    axis = vec2<f32>(cos(_e45), sin(_e49));
    let _e52 = relative;
    let _e54 = axis;
    along = dot(_e52.xy, _e54);
    let _e56 = axis;
    let _e58 = relative[2u];
    let _e59 = along;
    let _e62 = unnamed_1.shadowProjection[0u];
    let _e66 = relative[2u];
    let _e69 = unnamed_1.shadowProjection[1u];
    let _e73 = relative;
    let _e75 = (_e73.xy + (_e56 * ((_e58 * (_e59 + _e62)) / (_e66 - _e69))));
    relative[0u] = _e75.x;
    relative[1u] = _e75.y;
    let _e80 = relative;
    let _e82 = unnamed_1.shadowOrigin;
    return (_e80 + _e82.xyz);
}

fn loadBoneRow_u0028_u1_u003b(row: ptr<function, u32>) -> vec4<f32> {
    var param_14: u32;
    var param_15: u32;
    var param_16: u32;
    var param_17: u32;

    let _e39 = (*row);
    param_14 = _e39;
    param_15 = 1024u;
    let _e40 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param_14), (&param_15));
    let _e42 = (*row);
    param_16 = _e42;
    param_17 = 1024u;
    let _e43 = WebTierTexel_u0028_u1_u003b_u1_u003b((&param_16), (&param_17));
    let _e45 = textureLoad(boneTexels, _e40.xy, _e43.z);
    return bitcast<vec4<f32>>(_e45);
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

    let _e46 = (*boneIndex);
    let _e48 = (*boneIndex);
    let _e51 = unnamed.palette[1u];
    if ((_e46 < 0i) || (_e48 >= bitcast<i32>(_e51))) {
        let _e55 = (*position_2);
        return _e55;
    }
    let _e58 = unnamed.palette[0u];
    let _e59 = (*boneIndex);
    row_1 = (_e58 + (bitcast<u32>(_e59) * 3u));
    let _e63 = row_1;
    param_18 = _e63;
    let _e64 = loadBoneRow_u0028_u1_u003b((&param_18));
    row0_ = _e64;
    let _e65 = row_1;
    param_19 = (_e65 + 1u);
    let _e67 = loadBoneRow_u0028_u1_u003b((&param_19));
    row1_ = _e67;
    let _e68 = row_1;
    param_20 = (_e68 + 2u);
    let _e70 = loadBoneRow_u0028_u1_u003b((&param_20));
    row2_ = _e70;
    let _e73 = unnamed.boneScaleAndRestPoseScale[0u];
    if (_e73 == 1f) {
        let _e77 = unnamed.boneScaleAndRestPoseScale[1u];
        let _e81 = unnamed.boneScaleAndRestPoseScale[1u];
        restScale = select(1f, _e81, (_e77 != 0f));
        let _e83 = (*position_2);
        let _e84 = restScale;
        let _e85 = (_e83 * _e84);
        restPosition = vec4<f32>(_e85.x, _e85.y, _e85.z, 1f);
        let _e90 = row0_;
        let _e91 = restPosition;
        let _e93 = row1_;
        let _e94 = restPosition;
        let _e96 = row2_;
        let _e97 = restPosition;
        transformed = vec3<f32>(dot(_e90, _e91), dot(_e93, _e94), dot(_e96, _e97));
    } else {
        let _e100 = row0_;
        let _e102 = (*position_2);
        let _e104 = row1_;
        let _e106 = (*position_2);
        let _e108 = row2_;
        let _e110 = (*position_2);
        transformed = vec3<f32>(dot(_e100.xyz, _e102), dot(_e104.xyz, _e106), dot(_e108.xyz, _e110));
        let _e113 = transformed;
        let _e116 = unnamed.boneScaleAndRestPoseScale[0u];
        let _e119 = row0_[3u];
        let _e121 = row1_[3u];
        let _e123 = row2_[3u];
        transformed = ((_e113 * _e116) + vec3<f32>(_e119, _e121, _e123));
    }
    let _e128 = unnamed.palette[2u];
    if (_e128 != 0u) {
        let _e131 = unnamed.bodyOriginAndScale;
        let _e133 = transformed;
        let _e136 = unnamed.bodyOriginAndScale[3u];
        transformed = (_e131.xyz + (_e133 * _e136));
    }
    let _e139 = transformed;
    return _e139;
}

fn skinnedPosition_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf4_u002d_i11_u003b(input: ptr<function, VSInput>) -> vec3<f32> {
    var param_21: vec3<f32>;
    var param_22: i32;

    let _e38 = (*input).pos;
    param_21 = _e38;
    let _e40 = (*input).positionBoneIndex;
    param_22 = _e40;
    let _e41 = transformPosition_u0028_vf3_u003b_i1_u003b((&param_21), (&param_22));
    return _e41;
}

fn u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf4_u002d_i11_u003b(input_1: ptr<function, VSInput>) -> VSOutput {
    var position_3: vec3<f32>;
    var param_23: VSInput;
    var param_24: vec3<f32>;
    var param_25: f32;
    var param_26: f32;
    var output: VSOutput;
    var param_27: vec3<f32>;
    var range: f32;

    let _e43 = (*input_1);
    param_23 = _e43;
    let _e44 = skinnedPosition_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf4_u002d_i11_u003b((&param_23));
    param_24 = _e44;
    let _e45 = shearShadow_u0028_vf3_u003b((&param_24));
    position_3 = _e45;
    let _e47 = position_3[0u];
    param_25 = _e47;
    let _e49 = position_3[1u];
    param_26 = _e49;
    let _e50 = terrainHeight_u0028_f1_u003b_f1_u003b((&param_25), (&param_26));
    position_3[2u] = (_e50 + 5f);
    let _e53 = position_3;
    param_27 = _e53;
    let _e54 = clipPosition_u0028_vf3_u003b((&param_27));
    output.pos = _e54;
    output.uv = vec2<f32>(0f, 0f);
    let _e58 = (*input_1).color;
    output.color = _e58;
    let _e62 = unnamed.fogParameters[1u];
    let _e65 = unnamed.fogParameters[0u];
    range = (_e62 - _e65);
    let _e67 = range;
    let _e71 = unnamed.fogParameters[1u];
    let _e74 = output.pos[3u];
    let _e77 = range;
    output.fogFactor = select(1f, clamp(((_e71 - abs(_e74)) / _e77), 0f, 1f), (_e67 > 0.001f));
    let _e82 = output;
    return _e82;
}

fn main_1() {
    var input_2: VSInput;
    var flattenTemp: VSOutput;
    var param_28: VSInput;

    let _e37 = input_u002e_pos_1;
    input_2.pos = _e37;
    let _e39 = input_u002e_color_1;
    input_2.color = _e39;
    let _e41 = input_u002e_positionBoneIndex_1;
    input_2.positionBoneIndex = _e41;
    let _e43 = input_2;
    param_28 = _e43;
    let _e44 = u0040_main_u0028_struct_u002d_VSInput_u002d_vf3_u002d_vf4_u002d_i11_u003b((&param_28));
    flattenTemp = _e44;
    let _e46 = flattenTemp.pos;
    u0040_entryPointOutput_u002e_pos = _e46;
    let _e48 = flattenTemp.uv;
    u0040_entryPointOutput_u002e_uv = _e48;
    let _e50 = flattenTemp.color;
    u0040_entryPointOutput_u002e_color = _e50;
    let _e52 = flattenTemp.fogFactor;
    u0040_entryPointOutput_u002e_fogFactor = _e52;
    return;
}

@vertex 
fn main(@location(0) input_u002e_pos: vec3<f32>, @location(3) input_u002e_color: vec4<f32>, @location(4) input_u002e_positionBoneIndex: i32) -> VertexOutput {
    input_u002e_pos_1 = input_u002e_pos;
    input_u002e_color_1 = input_u002e_color;
    input_u002e_positionBoneIndex_1 = input_u002e_positionBoneIndex;
    main_1();
    let _e10 = u0040_entryPointOutput_u002e_pos;
    let _e11 = u0040_entryPointOutput_u002e_uv;
    let _e12 = u0040_entryPointOutput_u002e_color;
    let _e13 = u0040_entryPointOutput_u002e_fogFactor;
    return VertexOutput(_e10, _e11, _e12, _e13);
}
