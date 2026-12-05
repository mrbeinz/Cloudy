cmake_minimum_required(VERSION 3.20)
project(cloudy CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# CLOUDY_VERSION is injected by CI from the workflow run number (e.g. v0.12.47).
# Falls back to a dev string for local builds.
if(NOT DEFINED CLOUDY_VERSION OR CLOUDY_VERSION STREQUAL "")
    set(CLOUDY_VERSION "v0.12.0-dev")
endif()
message(STATUS "Cloudy version: ${CLOUDY_VERSION}")

if(MSVC)
    add_compile_options(/W4 /permissive- /MP /utf-8 /Zi /wd4100 /wd4505)
    add_link_options(/DEBUG)
endif()

find_package(imgui CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

file(GLOB_RECURSE APP_SRC
    src/*.cpp
    src/*.h
)

add_executable(cloudy WIN32 ${APP_SRC})

target_include_directories(cloudy PRIVATE src)
target_compile_definitions(cloudy PRIVATE CLOUDY_VERSION_STR="${CLOUDY_VERSION}")

target_link_libraries(cloudy PRIVATE
    imgui::imgui
    nlohmann_json::nlohmann_json
    d3d11
    dxgi
    d3dcompiler
    dwmapi
    psapi
    winhttp
)

set_target_properties(cloudy PROPERTIES
    OUTPUT_NAME "cloudy"
)
