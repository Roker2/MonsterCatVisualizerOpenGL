# Copyright (c) 2026 Dzmitry Minko
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.16)

project(MonsterCatVisualizerOpenGL)
set(CMAKE_CXX_STANDARD 17)

set(BUILD_SHARED_LIBS OFF)

set(CMAKE_MSVC_RUNTIME_LIBRARY
    "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

include(FetchContent)

FetchContent_Declare(
  MonsterCatVisualizerBase
  GIT_REPOSITORY https://github.com/Roker2/MonsterCatVisualizerBase.git
)
FetchContent_MakeAvailable(MonsterCatVisualizerBase)

set(GLFW_BUILD_EXAMPLES OFF)
set(GLFW_BUILD_TESTS OFF)
set(GLFW_BUILD_DOCS OFF)
set(GLFW_INSTALL OFF)

FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.5.1
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glfw)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_library(MonsterCatVisualizerOpenGL STATIC ${SOURCES})

option(MCV_ENABLE_PROFILING "Enable FPS profiling" OFF)

if(MCV_ENABLE_PROFILING)
    target_compile_definitions(MonsterCatVisualizerOpenGL PRIVATE MCV_ENABLE_PROFILING)
endif()

target_include_directories(MonsterCatVisualizerOpenGL PUBLIC include)

find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)

add_library(glad STATIC external/glad/src/gl.c)
target_include_directories(glad PUBLIC external/glad/include)

target_link_libraries(MonsterCatVisualizerOpenGL
    PUBLIC
        MonsterCatVisualizerBase
        glad
    PRIVATE
        glfw
        OpenGL::GL
        Threads::Threads
)

# Embed GLSL sources into a generated C++ header.
set(SHADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders")

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${SHADER_DIR}/cloud.vert"
    "${SHADER_DIR}/cloud.frag"
    "${SHADER_DIR}/line.vert"
    "${SHADER_DIR}/line.frag"
    "${SHADER_DIR}/particle.vert"
    "${SHADER_DIR}/particle.frag"
    "${SHADER_DIR}/musicBar.vert"
    "${SHADER_DIR}/musicBar.frag"
    "${SHADER_DIR}/backgroundTexture.vert"
    "${SHADER_DIR}/backgroundTexture.frag"
)

file(READ "${SHADER_DIR}/cloud.vert" CLOUD_VERT)
file(READ "${SHADER_DIR}/cloud.frag" CLOUD_FRAG)
file(READ "${SHADER_DIR}/line.vert" LINE_VERT)
file(READ "${SHADER_DIR}/line.frag" LINE_FRAG)
file(READ "${SHADER_DIR}/particle.vert" PARTICLE_VERT)
file(READ "${SHADER_DIR}/particle.frag" PARTICLE_FRAG)
file(READ "${SHADER_DIR}/musicBar.vert" MUSICBAR_VERT)
file(READ "${SHADER_DIR}/musicBar.frag" MUSICBAR_FRAG)
file(READ "${SHADER_DIR}/backgroundTexture.vert" BACKGROUND_TEXTURE_VERT)
file(READ "${SHADER_DIR}/backgroundTexture.frag" BACKGROUND_TEXTURE_FRAG)

configure_file(
    "${SHADER_DIR}/shaders.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/shaders.h"
    @ONLY
)

target_include_directories(MonsterCatVisualizerOpenGL PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

add_subdirectory(targets/standalone)
if(WIN32)
    add_subdirectory(targets/screensaver/win32)
endif()
