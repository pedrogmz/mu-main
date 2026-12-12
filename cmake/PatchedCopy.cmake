# mu_patched_copy(SOURCE <file> PATCH <patch>... OUTPUT_DIR <dir> MARKER <text>...)
#
# Copies SOURCE into OUTPUT_DIR and applies each PATCH to the copy, in order. SOURCE itself is never
# changed, so a cached or overridden dependency and a revised patch cannot conflict. git's exit code
# alone does not prove that a patch landed, so the copy must contain every MARKER. The inputs and the copy are
# configure dependencies, so a build reconfigures when an input changed or the copy was removed or
# edited, and the copy is then made again; otherwise configure does no work.
function(mu_patched_copy)
    cmake_parse_arguments(PARSE_ARGV 0 arg "" "SOURCE;OUTPUT_DIR" "PATCH;MARKER")
    set(apply_script "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/ApplyGitPatch.cmake")
    get_filename_component(name "${arg_SOURCE}" NAME)
    set(output "${arg_OUTPUT_DIR}/${name}")
    set(stamp_file "${output}.stamp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${arg_SOURCE}" ${arg_PATCH} "${apply_script}" "${output}")

    file(SHA256 "${arg_SOURCE}" source_hash)
    set(inputs "${source_hash}")
    foreach(patch IN LISTS arg_PATCH)
        file(SHA256 "${patch}" patch_hash)
        string(APPEND inputs " ${patch_hash}")
    endforeach()
    file(SHA256 "${apply_script}" script_hash)
    string(APPEND inputs " ${script_hash}")
    if(EXISTS "${output}" AND EXISTS "${stamp_file}")
        file(SHA256 "${output}" output_hash)
        file(READ "${stamp_file}" stamp)
        if(stamp STREQUAL "${inputs} ${output_hash}")
            return()
        endif()
    endif()

    set(staging "${CMAKE_BINARY_DIR}/patched-copy-staging/${name}")
    file(REMOVE_RECURSE "${staging}")
    file(MAKE_DIRECTORY "${staging}" "${arg_OUTPUT_DIR}")
    file(COPY_FILE "${arg_SOURCE}" "${staging}/${name}")
    # The script finds git on its own; pass the configured one so a git outside PATH works too.
    set(git_argument "")
    if(GIT_EXECUTABLE)
        set(git_argument "-DGIT_EXECUTABLE=${GIT_EXECUTABLE}")
    endif()
    set(logs "")
    foreach(patch IN LISTS arg_PATCH)
        execute_process(
            COMMAND "${CMAKE_COMMAND}" ${git_argument} "-DSOURCE_DIR=${staging}" "-DPATCH_FILE=${patch}"
                -P "${apply_script}"
            RESULT_VARIABLE result
            OUTPUT_VARIABLE log
            ERROR_VARIABLE log
        )
        if(NOT result EQUAL 0)
            message(FATAL_ERROR "${patch} does not apply to ${arg_SOURCE} with the patches before it:\n${log}")
        endif()
        string(APPEND logs "${log}")
    endforeach()
    foreach(marker IN LISTS arg_MARKER)
        file(STRINGS "${staging}/${name}" marker_lines REGEX "${marker}" LIMIT_COUNT 1)
        if(NOT marker_lines)
            message(FATAL_ERROR "git applied ${arg_PATCH}, but the copy of ${name} lacks \"${marker}\":\n${logs}")
        endif()
    endforeach()

    # Only a changed copy is written, so dependent code is not rebuilt for nothing.
    file(COPY_FILE "${staging}/${name}" "${output}" ONLY_IF_DIFFERENT)
    file(REMOVE_RECURSE "${CMAKE_BINARY_DIR}/patched-copy-staging")
    file(SHA256 "${output}" output_hash)
    file(WRITE "${stamp_file}" "${inputs} ${output_hash}")
endfunction()
