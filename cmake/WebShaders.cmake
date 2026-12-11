# The browser's shaders, compiled from the browser tier of the HLSL (MU_WEB_GPU_TIER, src/shaders/web_tier.hlsli): the
# bones and terrain heights come from textures, there is no clip distance. Target WebShaders rewrites the checked-in
# src/shaders/compiled/*.wgsl, which the browser build loads; run it after changing a shader and commit the result:
#
#     cmake --build <build folder> --target WebShaders
#
# It needs glslangValidator (GLSLANG_EXE), naga (NAGA_EXE, `cargo install naga-cli --version 30.0.2 --locked`, as CI)
# and Python 3. With spirv-cross (SPIRV_CROSS_EXE) it also converts each shader the WebGL client will use to GLSL ES
# 3.00 in <build folder>/web-shaders, so a change WebGL2 cannot run fails here.
include_guard(GLOBAL)

# Shaders the WebGL client goes without: FSR's EASU upscale gathers texels, which GLSL ES 3.00 lacks.
set(MU_WEBGL_EXCLUDED_SHADERS post_fsr_easu.frag)

function(mu_add_web_shader output_stage source_stage variant_dir)
    string(REGEX REPLACE "^.*\\." "" stage "${output_stage}")
    set(src "${MU_SHADER_SOURCE_DIR}/${source_stage}.hlsl")
    set(spv "${MU_WEB_SHADER_OUTPUT_DIR}/${output_stage}.spv")
    set(wgsl "${MU_SHADER_COMPILED_DIR}/${output_stage}.wgsl")
    set(include_dirs ${variant_dir} "${MU_SHADER_ROLES_DIR}")
    set(glslang_includes)
    foreach(include_dir IN LISTS include_dirs)
        list(APPEND glslang_includes "-I${include_dir}")
    endforeach()
    mu_shader_include_files(shader_files "${src}" ${include_dirs})

    add_custom_command(
        OUTPUT "${spv}"
        COMMAND "${GLSLANG_EXE}" -V -D -S "${stage}" -e main -DMU_WEB_GPU_TIER=1 ${glslang_includes} -o "${spv}"
            "${src}"
        DEPENDS "${src}" ${shader_files} "${GLSLANG_EXE}"
        COMMENT "HLSL to SPIR-V (browser tier): ${output_stage}.hlsl"
        VERBATIM
    )
    add_custom_command(
        OUTPUT "${wgsl}"
        COMMAND "${CMAKE_COMMAND}" -E env "NAGA=${NAGA_EXE}" "${Python3_EXECUTABLE}" "${MU_SPV2WGSL_SCRIPT}" "${spv}"
            "${wgsl}"
        DEPENDS "${spv}" "${MU_SPV2WGSL_SCRIPT}" "${NAGA_EXE}"
        COMMENT "SPIR-V to WGSL: ${output_stage}.wgsl"
        VERBATIM
    )
    set(outputs "${wgsl}")

    if(SPIRV_CROSS_EXE AND NOT output_stage IN_LIST MU_WEBGL_EXCLUDED_SHADERS)
        set(gles "${MU_WEB_SHADER_OUTPUT_DIR}/${output_stage}.gles")
        add_custom_command(
            OUTPUT "${gles}"
            COMMAND "${SPIRV_CROSS_EXE}" --es --version 300 "${spv}" --output "${gles}"
            DEPENDS "${spv}" "${SPIRV_CROSS_EXE}"
            COMMENT "SPIR-V to GLSL ES 3.00: ${output_stage}.spv"
            VERBATIM
        )
        list(APPEND outputs "${gles}")
    endif()
    set(MU_WEB_SHADER_OUTPUTS ${MU_WEB_SHADER_OUTPUTS} ${outputs} PARENT_SCOPE)
endfunction()

find_program(NAGA_EXE NAMES naga DOC "naga (naga-cli) SPIR-V to WGSL converter")
find_package(Python3 COMPONENTS Interpreter QUIET)
if(NOT GLSLANG_EXE)
    find_program(GLSLANG_EXE NAMES glslangValidator glslang DOC "glslang HLSL/GLSL to SPIR-V compiler")
endif()
if(NOT SPIRV_CROSS_EXE)
    find_program(SPIRV_CROSS_EXE NAMES spirv-cross DOC "SPIR-V cross-compiler")
endif()

if(NOT NAGA_EXE OR NOT GLSLANG_EXE OR NOT Python3_Interpreter_FOUND)
    message(STATUS "WebShaders target unavailable: it needs glslangValidator, naga and Python 3")
    return()
endif()

set(MU_WEB_SHADER_OUTPUT_DIR "${CMAKE_BINARY_DIR}/web-shaders")
set(MU_SPV2WGSL_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/../tools/spv2wgsl.py")
file(MAKE_DIRECTORY "${MU_WEB_SHADER_OUTPUT_DIR}")

set(MU_WEB_SHADER_OUTPUTS)
foreach(shader_stage IN LISTS MU_SHADER_STAGE_NAMES)
    mu_add_web_shader("${shader_stage}" "${shader_stage}" "")
endforeach()
foreach(shader_variant IN LISTS MU_SHADER_VARIANTS)
    string(REPLACE "|" ";" variant_fields "${shader_variant}")
    list(GET variant_fields 0 variant_stage)
    list(GET variant_fields 1 source_stage)
    list(GET variant_fields 2 variant_dir)
    mu_add_web_shader("${variant_stage}" "${source_stage}" "${variant_dir}")
endforeach()
add_custom_target(WebShaders DEPENDS ${MU_WEB_SHADER_OUTPUTS})
