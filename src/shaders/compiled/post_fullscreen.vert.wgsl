struct VSInput {
    vertexId: u32,
}

struct VSOutput {
    pos: vec4<f32>,
    uv: vec2<f32>,
}

struct VertexOutput {
    @builtin(position) member: vec4<f32>,
    @location(0) member_1: vec2<f32>,
}

var<private> input_u002e_vertexId_1: u32;
var<private> u0040_entryPointOutput_u002e_pos: vec4<f32> = vec4<f32>(0f, 0f, 0f, 1f);
var<private> u0040_entryPointOutput_u002e_uv: vec2<f32>;

fn u0040_main_u0028_struct_u002d_VSInput_u002d_u11_u003b(input: ptr<function, VSInput>) -> VSOutput {
    var uv: vec2<f32>;
    var o: VSOutput;

    let _e15 = (*input).vertexId;
    let _e21 = (*input).vertexId;
    uv = vec2<f32>(f32(((_e15 << bitcast<u32>(1i)) & 2u)), f32((_e21 & 2u)));
    let _e26 = uv[0u];
    let _e30 = uv[1u];
    o.pos = vec4<f32>(((_e26 * 2f) - 1f), (1f - (_e30 * 2f)), 0f, 1f);
    let _e35 = uv;
    o.uv = _e35;
    let _e37 = o;
    return _e37;
}

fn main_1() {
    var input_1: VSInput;
    var flattenTemp: VSOutput;
    var param: VSInput;

    let _e14 = input_u002e_vertexId_1;
    input_1.vertexId = _e14;
    let _e16 = input_1;
    param = _e16;
    let _e17 = u0040_main_u0028_struct_u002d_VSInput_u002d_u11_u003b((&param));
    flattenTemp = _e17;
    let _e19 = flattenTemp.pos;
    u0040_entryPointOutput_u002e_pos = _e19;
    let _e21 = flattenTemp.uv;
    u0040_entryPointOutput_u002e_uv = _e21;
    return;
}

@vertex 
fn main(@builtin(vertex_index) input_u002e_vertexId: u32) -> VertexOutput {
    input_u002e_vertexId_1 = input_u002e_vertexId;
    main_1();
    let _e4 = u0040_entryPointOutput_u002e_pos;
    let _e5 = u0040_entryPointOutput_u002e_uv;
    return VertexOutput(_e4, _e5);
}
