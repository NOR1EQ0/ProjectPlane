# Acquires EUI-NEO and exposes it as the `eui_neo` target (EUI-NEO itself also
# provides the `eui::neo` alias).
#
# Two acquisition modes:
#   - EUI_NEO_SOURCE_DIR points at a local source tree -> add_subdirectory()
#   - otherwise FetchContent clones it, falling back to the AtomGit mirror
#     when github.com is unreachable.

include_guard(GLOBAL)

if(TARGET eui_neo)
    message(STATUS "EUI-NEO is already available as the eui_neo target")
    return()
endif()

# Optionally point at a local source tree (for example submodules/EUI-NEO) to
# build offline; leave empty to let FetchContent download it at configure time.
set(EUI_NEO_SOURCE_DIR "" CACHE PATH "Local EUI-NEO source directory; empty means download automatically")
set(EUI_NEO_GIT_TAG "v0.6.2" CACHE STRING "EUI-NEO tag or commit; set to main to follow the latest code")

if(EUI_NEO_SOURCE_DIR)
    if(NOT EXISTS "${EUI_NEO_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR
            "EUI_NEO_SOURCE_DIR is not an EUI-NEO source tree (no CMakeLists.txt): "
            "${EUI_NEO_SOURCE_DIR}")
    endif()
    add_subdirectory("${EUI_NEO_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/eui_neo")
    return()
endif()

include(FetchContent)

find_package(Git QUIET)
if(NOT Git_FOUND)
    message(FATAL_ERROR
        "Fetching EUI-NEO requires git. Install it and add it to PATH, "
        "or set EUI_NEO_SOURCE_DIR to a local source tree.")
endif()

set(eui_neo_repository "https://github.com/sudoevolve/EUI-NEO.git")
execute_process(
    COMMAND "${GIT_EXECUTABLE}" ls-remote ${eui_neo_repository} HEAD
    RESULT_VARIABLE eui_neo_github_status
    OUTPUT_QUIET ERROR_QUIET
    TIMEOUT 15
)
if(NOT eui_neo_github_status MATCHES "^0$")
    message(STATUS "GitHub is unreachable; fetching EUI-NEO from the AtomGit mirror")
    set(eui_neo_repository "https://atomgit.com/sudoevolve/EUI-NEO.git")
endif()

FetchContent_Declare(eui_neo
    GIT_REPOSITORY ${eui_neo_repository}
    GIT_TAG ${EUI_NEO_GIT_TAG}
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(eui_neo)
