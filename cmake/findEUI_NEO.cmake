# Acquires EUI-NEO and exposes it as the `eui_neo` target (EUI-NEO itself also
# provides the `eui::neo` alias).
#
# EUI-NEO is cloned with git into the build tree, falling back to the AtomGit
# mirror when github.com is unreachable. EUI_NEO_GIT_TAG pins the tag/branch to
# build; leaving it empty follows the newest version tag found on the remote.

include_guard(GLOBAL)

if(TARGET eui_neo)
    message(STATUS "EUI-NEO is already available as the eui_neo target")
    return()
endif()

set(EUI_NEO_GIT_TAG "" CACHE STRING "EUI-NEO tag or branch; empty means the latest version tag")
set(EUI_NEO_CLONE_TIMEOUT "" CACHE STRING "Seconds allowed for cloning and submodule update; empty means no limit")

message(STATUS "Acquiring EUI-NEO ...")

include(FetchContent)

find_package(Git QUIET)
if(NOT Git_FOUND)
    message(FATAL_ERROR "Acquiring EUI-NEO requires git. Install it and add it to PATH.")
endif()

if(EUI_NEO_CLONE_TIMEOUT AND NOT EUI_NEO_CLONE_TIMEOUT MATCHES "^[0-9]+$")
    message(FATAL_ERROR
        "EUI_NEO_CLONE_TIMEOUT must be a whole number of seconds or empty: "
        "${EUI_NEO_CLONE_TIMEOUT}")
endif()

# Probe the remotes once: the first reachable one is cloned from, and its tag
# list resolves EUI_NEO_GIT_TAG when the caller did not pin one.
set(eui_neo_repository "")
set(eui_neo_remote_tags "")
foreach(eui_neo_candidate
        "https://github.com/sudoevolve/EUI-NEO.git"
        "https://atomgit.com/sudoevolve/EUI-NEO.git")
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" ls-remote --tags --refs --sort=-v:refname "${eui_neo_candidate}"
        RESULT_VARIABLE eui_neo_probe_status
        OUTPUT_VARIABLE eui_neo_remote_tags
        ERROR_QUIET
        TIMEOUT 15
    )
    if(eui_neo_probe_status MATCHES "^0$")
        set(eui_neo_repository "${eui_neo_candidate}")
        break()
    endif()
    set(eui_neo_remote_tags "")
endforeach()

if(NOT eui_neo_repository)
    message(FATAL_ERROR
        "Neither github.com nor the AtomGit mirror is reachable; "
        "check the network or the git proxy settings.")
endif()
if(NOT eui_neo_repository STREQUAL "https://github.com/sudoevolve/EUI-NEO.git")
    message(STATUS "GitHub is unreachable; using the AtomGit mirror")
endif()

if(NOT EUI_NEO_GIT_TAG)
    string(REPLACE "\n" ";" eui_neo_tag_lines "${eui_neo_remote_tags}")
    foreach(eui_neo_tag_line IN LISTS eui_neo_tag_lines)
        if(eui_neo_tag_line MATCHES "[ \t]refs/tags/(v?[0-9]+(\\.[0-9]+)*)$")
            set(EUI_NEO_GIT_TAG "${CMAKE_MATCH_1}")
            break()
        endif()
    endforeach()
    if(NOT EUI_NEO_GIT_TAG)
        message(FATAL_ERROR
            "Could not determine the latest EUI-NEO tag; set EUI_NEO_GIT_TAG explicitly.")
    endif()
    message(STATUS "EUI-NEO has no pinned tag; using the latest one: ${EUI_NEO_GIT_TAG}")
endif()

set(eui_neo_source_dir "${FETCHCONTENT_BASE_DIR}/eui_neo-src")

# Reuse an existing checkout only when it is complete and already at the
# requested ref; anything else (missing, interrupted clone, other ref) is
# cloned again from scratch.
set(eui_neo_clone_required TRUE)
if(EXISTS "${eui_neo_source_dir}/.git" AND EXISTS "${eui_neo_source_dir}/CMakeLists.txt")
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${eui_neo_source_dir}" rev-parse -q --verify "HEAD^{commit}"
        RESULT_VARIABLE eui_neo_head_status
        OUTPUT_VARIABLE eui_neo_head_sha
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${eui_neo_source_dir}" rev-parse -q --verify "${EUI_NEO_GIT_TAG}^{commit}"
        RESULT_VARIABLE eui_neo_tag_status
        OUTPUT_VARIABLE eui_neo_tag_sha
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    if(eui_neo_head_status EQUAL 0 AND eui_neo_tag_status EQUAL 0 AND eui_neo_head_sha STREQUAL eui_neo_tag_sha)
        set(eui_neo_clone_required FALSE)
    endif()
endif()

if(eui_neo_clone_required)
    message(STATUS "Cloning EUI-NEO from ${eui_neo_repository}")
    set(eui_neo_timeout_args "")
    if(EUI_NEO_CLONE_TIMEOUT)
        set(eui_neo_timeout_args TIMEOUT "${EUI_NEO_CLONE_TIMEOUT}")
    endif()
    file(REMOVE_RECURSE "${eui_neo_source_dir}")
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" clone --depth 1 --branch "${EUI_NEO_GIT_TAG}"
                "${eui_neo_repository}" "${eui_neo_source_dir}"
        RESULT_VARIABLE eui_neo_clone_status
        ${eui_neo_timeout_args}
    )
    if(NOT eui_neo_clone_status MATCHES "^0$")
        message(FATAL_ERROR
            "Failed to clone EUI-NEO from ${eui_neo_repository} at ${EUI_NEO_GIT_TAG}: "
            "${eui_neo_clone_status}")
    endif()
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${eui_neo_source_dir}" submodule update --recursive --init
        RESULT_VARIABLE eui_neo_submodule_status
        ${eui_neo_timeout_args}
    )
    if(NOT eui_neo_submodule_status MATCHES "^0$")
        message(FATAL_ERROR "Failed to update EUI-NEO submodules in ${eui_neo_source_dir}")
    endif()
endif()

FetchContent_Declare(eui_neo SOURCE_DIR "${eui_neo_source_dir}")
FetchContent_MakeAvailable(eui_neo)

message(STATUS "EUI-NEO acquired from ${eui_neo_repository} (${EUI_NEO_GIT_TAG})")
