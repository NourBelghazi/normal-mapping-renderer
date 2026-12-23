cmake_minimum_required(VERSION 3.25)
project(renderer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_compile_options(/W4 /WX /permissive- /utf-8)
add_compile_definitions(UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)

include(cmake/CompileShader.cmake)

# Dependencies only point one way: app -> renderer -> gpu.
add_library(gpu STATIC
    src/gpu/command_list.cpp
    src/gpu/command_queue.cpp
    src/gpu/device.cpp
    src/gpu/error.cpp
    src/gpu/fence.cpp
    src/gpu/frame_scheduler.cpp
    src/gpu/graphics_pipeline.cpp
    src/gpu/shader_program.cpp
    src/gpu/swap_chain.cpp)
target_include_directories(gpu PUBLIC src)
target_link_libraries(gpu PRIVATE d3d12 dxgi dxguid)
target_compile_definitions(gpu PRIVATE GPU_DEBUG_LAYER=$<IF:$<CONFIG:Debug>,true,false>)

add_library(scene_renderer STATIC src/renderer/triangle_renderer.cpp)
target_link_libraries(scene_renderer PUBLIC gpu)

add_executable(renderer src/app/app.cpp src/app/main.cpp src/app/window.cpp)
target_link_libraries(renderer PRIVATE scene_renderer)

compile_shader(renderer shaders/triangle.hlsl vertex)
compile_shader(renderer shaders/triangle.hlsl pixel)
