cmake_minimum_required(VERSION 3.14)
project(ProjectPlane LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT WIN32)
    message(FATAL_ERROR "This project is a Windows-only program")
endif()

if(MSVC)
    add_compile_options(
        /sdl /we4313 /we4473 /we4477 /we4715 /we4716
    )
endif()

# Acquires EUI-NEO through cmake/findEUI_NEO.cmake, which provides the
# `eui_neo` target (and the `eui::neo` alias) used below.
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(findEUI_NEO)

# MinHook comes from the vcpkg manifest (see vcpkg.json) and is Windows-only.
find_package(minhook CONFIG REQUIRED)

add_executable(ProjectPlane src/main.cpp)
add_library(PPLoader MODULE src/loader.c)
target_link_libraries(PPLoader PRIVATE minhook::minhook)

eui_neo_configure_app(ProjectPlane)
