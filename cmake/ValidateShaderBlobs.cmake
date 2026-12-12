cmake_minimum_required(VERSION 3.25)

# Checks the blobs in MU_SHADER_BLOB_DIR. Included by the build without one, it only lists them (MU_SHADER_STAGE_NAMES,
# MU_SHADER_VARIANTS, MU_SHADER_BLOB_NAMES).
if(NOT DEFINED MU_SHADER_BLOB_DIR OR MU_SHADER_BLOB_DIR STREQUAL "")
    if(CMAKE_SCRIPT_MODE_FILE)
        message(FATAL_ERROR "MU_SHADER_BLOB_DIR is required")
    endif()
    set(mu_shader_blobs_list_only TRUE)
elseif(NOT IS_DIRECTORY "${MU_SHADER_BLOB_DIR}")
    message(FATAL_ERROR "Shader blob directory does not exist: ${MU_SHADER_BLOB_DIR}")
endif()

set(MU_SHADER_STAGE_NAMES
    basic_textured.vert
    basic_textured.frag
    basic_textured_fog.frag
    basic_colored.vert
    basic_colored.frag
    skinned_textured.vert
    skinned_weighted.vert
    skinned_shadow.vert
    skinned_weighted_shadow.vert
    skinned_lit.frag
    world_lit.vert
    world_lit.frag
    shadow_mask.frag
    shadow_volume.vert
    post_fullscreen.vert
    post_bloom_down.frag
    post_bloom_up.frag
    post_composite.frag
    post_ao.frag
    post_ao_blur.frag
    post_ao_upsample.frag
    post_fxaa.frag
    post_fsr_easu.frag
    post_fsr_rcas.frag
    sun_depth.frag
    ui_model_resolve.frag
    ui_model_coverage.frag
    # Without SV_ClipDistance, for GPUs lacking it (GpuDeviceFeatures.h).
    basic_textured_noclip.vert
    skinned_textured_noclip.vert
    skinned_shadow_noclip.vert
    skinned_weighted_noclip.vert
    skinned_weighted_shadow_noclip.vert
    world_lit_noclip.vert
)
# Each "<variant>|<shader>|<variant folder>" (ShaderVariants.cmake).
include("${CMAKE_CURRENT_LIST_DIR}/ShaderVariants.cmake")
mu_shader_variants(MU_SHADER_VARIANTS "${CMAKE_CURRENT_LIST_DIR}/../src/shaders" ${MU_SHADER_STAGE_NAMES})
# The shaders the WebGL client goes without, so with no .gles: FSR's EASU upscale gathers texels, which GLSL ES 3.00
# lacks.
set(MU_WEBGL_EXCLUDED_SHADERS post_fsr_easu.frag)
set(MU_SHADER_BLOB_FORMATS spv msl dxil)
set(MU_SHADER_BLOB_NAMES)
set(MU_SHADER_WGSL_NAMES)
set(MU_SHADER_GLES_NAMES)
block(SCOPE_FOR VARIABLES)
    set(variant_stage_names)
    foreach(shader_variant IN LISTS MU_SHADER_VARIANTS)
        string(REPLACE "|" ";" variant_fields "${shader_variant}")
        list(GET variant_fields 0 variant_stage)
        list(APPEND variant_stage_names "${variant_stage}")
    endforeach()
    foreach(shader_stage IN LISTS MU_SHADER_STAGE_NAMES variant_stage_names)
        list(APPEND MU_SHADER_WGSL_NAMES "${shader_stage}.wgsl")
        if(NOT shader_stage IN_LIST MU_WEBGL_EXCLUDED_SHADERS)
            list(APPEND MU_SHADER_GLES_NAMES "${shader_stage}.gles")
        endif()
        foreach(format IN LISTS MU_SHADER_BLOB_FORMATS)
            list(APPEND MU_SHADER_BLOB_NAMES "${shader_stage}.${format}")
        endforeach()
    endforeach()
    set(MU_SHADER_BLOB_NAMES "${MU_SHADER_BLOB_NAMES}" PARENT_SCOPE)
    set(MU_SHADER_WGSL_NAMES "${MU_SHADER_WGSL_NAMES}" PARENT_SCOPE)
    set(MU_SHADER_GLES_NAMES "${MU_SHADER_GLES_NAMES}" PARENT_SCOPE)
endblock()
if(mu_shader_blobs_list_only)
    unset(mu_shader_blobs_list_only)
    return()
endif()

if(DEFINED MU_SHADER_WGSL_DIR AND NOT MU_SHADER_WGSL_DIR STREQUAL "")
    block(SCOPE_FOR VARIABLES)
        set(shader_wgsl_errors)
        foreach(wgsl_name IN LISTS MU_SHADER_WGSL_NAMES)
            set(wgsl_path "${MU_SHADER_WGSL_DIR}/${wgsl_name}")
            if(IS_DIRECTORY "${wgsl_path}")
                list(APPEND shader_wgsl_errors "${wgsl_name}: directory is not allowed")
                continue()
            endif()
            if(NOT EXISTS "${wgsl_path}")
                list(APPEND shader_wgsl_errors "${wgsl_name}: missing file")
                continue()
            endif()

            file(READ "${wgsl_path}" wgsl_contents)
            string(FIND "${wgsl_contents}" "fn main(" entry_point_position)
            if(entry_point_position EQUAL -1)
                list(APPEND shader_wgsl_errors "${wgsl_name}: missing WGSL main entry point")
            endif()
        endforeach()

        file(GLOB actual_wgsl_files LIST_DIRECTORIES FALSE "${MU_SHADER_WGSL_DIR}/*.wgsl")
        foreach(wgsl_path IN LISTS actual_wgsl_files)
            get_filename_component(wgsl_name "${wgsl_path}" NAME)
            if(NOT wgsl_name IN_LIST MU_SHADER_WGSL_NAMES)
                list(APPEND shader_wgsl_errors "${wgsl_name}: unexpected file")
            endif()
        endforeach()

        # The WebGL client's GLSL ES sits beside the WGSL.
        foreach(gles_name IN LISTS MU_SHADER_GLES_NAMES)
            set(gles_path "${MU_SHADER_WGSL_DIR}/${gles_name}")
            if(NOT EXISTS "${gles_path}" OR IS_DIRECTORY "${gles_path}")
                list(APPEND shader_wgsl_errors "${gles_name}: missing file")
                continue()
            endif()
            file(READ "${gles_path}" gles_contents)
            string(FIND "${gles_contents}" "#version 300 es" version_position)
            string(FIND "${gles_contents}" "void main()" entry_point_position)
            if(NOT version_position EQUAL 0 OR entry_point_position EQUAL -1)
                list(APPEND shader_wgsl_errors "${gles_name}: not a GLSL ES 3.00 shader with a main function")
            endif()
        endforeach()
        file(GLOB actual_gles_files LIST_DIRECTORIES FALSE "${MU_SHADER_WGSL_DIR}/*.gles")
        foreach(gles_path IN LISTS actual_gles_files)
            get_filename_component(gles_name "${gles_path}" NAME)
            if(NOT gles_name IN_LIST MU_SHADER_GLES_NAMES)
                list(APPEND shader_wgsl_errors "${gles_name}: unexpected file")
            endif()
        endforeach()

        if(shader_wgsl_errors)
            list(JOIN shader_wgsl_errors "\n  - " shader_wgsl_error_text)
            message(FATAL_ERROR
                "Browser shader validation failed for ${MU_SHADER_WGSL_DIR}:\n"
                "  - ${shader_wgsl_error_text}"
            )
        endif()

        list(LENGTH MU_SHADER_WGSL_NAMES wgsl_count)
        list(LENGTH MU_SHADER_GLES_NAMES gles_count)
        message(STATUS "Validated ${wgsl_count} WGSL and ${gles_count} GLSL ES shaders in ${MU_SHADER_WGSL_DIR}")
    endblock()
endif()

block(SCOPE_FOR VARIABLES)
    set(shader_blob_errors)
    foreach(blob_name IN LISTS MU_SHADER_BLOB_NAMES)
        set(blob_path "${MU_SHADER_BLOB_DIR}/${blob_name}")
        if(IS_SYMLINK "${blob_path}")
            list(APPEND shader_blob_errors "${blob_name}: symbolic link is not allowed")
            continue()
        endif()
        if(IS_DIRECTORY "${blob_path}")
            list(APPEND shader_blob_errors "${blob_name}: directory is not allowed")
            continue()
        endif()
        if(NOT EXISTS "${blob_path}")
            list(APPEND shader_blob_errors "${blob_name}: missing file")
            continue()
        endif()

        file(SIZE "${blob_path}" blob_size)
        if(blob_size EQUAL 0)
            list(APPEND shader_blob_errors "${blob_name}: empty file")
            continue()
        endif()

        if(blob_name MATCHES "\\.spv$")
            file(READ "${blob_path}" blob_header LIMIT 4 HEX)
            if(NOT blob_header STREQUAL "03022307")
                list(APPEND shader_blob_errors "${blob_name}: invalid SPIR-V header ${blob_header}")
            endif()
        elseif(blob_name MATCHES "\\.dxil$")
            file(READ "${blob_path}" blob_header LIMIT 4 HEX)
            if(NOT blob_header STREQUAL "44584243")
                list(APPEND shader_blob_errors "${blob_name}: invalid DXIL header ${blob_header}")
            endif()
        else()
            file(READ "${blob_path}" blob_contents)
            string(FIND "${blob_contents}" " main0(" entry_point_position)
            if(entry_point_position EQUAL -1)
                list(APPEND shader_blob_errors "${blob_name}: missing MSL main0 entry point")
            endif()
        endif()
    endforeach()

    file(GLOB actual_shader_blobs LIST_DIRECTORIES FALSE
        "${MU_SHADER_BLOB_DIR}/*.spv"
        "${MU_SHADER_BLOB_DIR}/*.msl"
        "${MU_SHADER_BLOB_DIR}/*.dxil"
    )
    foreach(blob_path IN LISTS actual_shader_blobs)
        get_filename_component(blob_name "${blob_path}" NAME)
        if(NOT blob_name IN_LIST MU_SHADER_BLOB_NAMES)
            list(APPEND shader_blob_errors "${blob_name}: unexpected file")
        endif()
    endforeach()

    if(shader_blob_errors)
        list(JOIN shader_blob_errors "\n  - " shader_blob_error_text)
        message(FATAL_ERROR
            "Shader blob validation failed for ${MU_SHADER_BLOB_DIR}:\n"
            "  - ${shader_blob_error_text}"
        )
    endif()

    list(LENGTH MU_SHADER_BLOB_NAMES shader_blob_count)
    message(STATUS "Validated ${shader_blob_count} shader blobs in ${MU_SHADER_BLOB_DIR}")
endblock()
