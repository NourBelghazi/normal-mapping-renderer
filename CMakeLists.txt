cmake_minimum_required(VERSION 3.26)
project(renderer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_compile_options(/W4 /WX /permissive- /utf-8)
add_compile_definitions(UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)

find_package(doctest CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(mikktspace CONFIG REQUIRED)
find_package(Stb REQUIRED)
find_path(CGLTF_INCLUDE_DIR cgltf.h REQUIRED)

include(cmake/CompileShader.cmake)

# Dependencies only point one way: app -> renderer -> gpu, and renderer -> scene.
add_library(gpu STATIC
    src/gpu/command_list.cpp
    src/gpu/command_queue.cpp
    src/gpu/constant_buffer.cpp
    src/gpu/depth_buffer.cpp
    src/gpu/device.cpp
    src/gpu/error.cpp
    src/gpu/fence.cpp
    src/gpu/frame_scheduler.cpp
    src/gpu/gpu_timer.cpp
    src/gpu/graphics_pipeline.cpp
    src/gpu/imgui_backend.cpp
    src/gpu/mapped_memory.cpp
    src/gpu/offscreen_target.cpp
    src/gpu/resource.cpp
    src/gpu/resource_creation.cpp
    src/gpu/root_signature.cpp
    src/gpu/shader.cpp
    src/gpu/swap_chain.cpp
    src/gpu/texture_heap.cpp
    src/gpu/uploader.cpp)
target_include_directories(gpu PUBLIC src)
target_link_libraries(gpu PRIVATE d3d12 dxgi dxguid imgui::imgui)
target_compile_definitions(gpu PRIVATE GPU_DEBUG_LAYER=$<IF:$<CONFIG:Debug>,true,false>)

add_library(scene STATIC
    src/scene/camera.cpp
    src/scene/gltf_loader.cpp
    src/scene/image.cpp
    src/scene/mesh.cpp
    src/scene/mipmaps.cpp
    src/scene/scene.cpp
    src/scene/tangents.cpp
    src/scene/third_party_implementations.cpp)
target_include_directories(scene PUBLIC src)
target_include_directories(scene SYSTEM PRIVATE ${CGLTF_INCLUDE_DIR} ${Stb_INCLUDE_DIR})
target_link_libraries(scene PRIVATE mikktspace::mikktspace)
# The C libraries use standard functions that MSVC would replace with its own.
set_source_files_properties(src/scene/third_party_implementations.cpp PROPERTIES
    COMPILE_DEFINITIONS _CRT_SECURE_NO_WARNINGS)

add_library(scene_renderer STATIC
    src/renderer/headless_renderer.cpp
    src/renderer/scene_renderer.cpp)
target_link_libraries(scene_renderer PUBLIC gpu scene)
compile_shader(scene_renderer shaders/surface.hlsl
    VERTEX vertexMain
    PIXEL litGeometryNormal litMappedNormal showGeometryNormal showMappedNormal
          showTangent showBitangent showUv)

add_executable(renderer
    src/app/app.cpp
    src/app/main.cpp
    src/app/offline_commands.cpp
    src/app/user_interface.cpp
    src/app/window.cpp)
target_link_libraries(renderer PRIVATE scene_renderer imgui::imgui)
add_custom_command(TARGET renderer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            ${CMAKE_SOURCE_DIR}/assets ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/assets
    VERBATIM)

add_executable(renderer_tests
    tests/camera_tests.cpp
    tests/image_comparison.cpp
    tests/main.cpp
    tests/mipmap_tests.cpp
    tests/render_tests.cpp
    tests/tangent_tests.cpp)
target_link_libraries(renderer_tests PRIVATE scene_renderer doctest::doctest)
target_compile_definitions(renderer_tests PRIVATE
    ASSET_DIRECTORY="${CMAKE_SOURCE_DIR}/assets"
    REFERENCE_DIRECTORY="${CMAKE_SOURCE_DIR}/tests/reference"
    SHADER_DIRECTORY="${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/shaders"
    OUTPUT_DIRECTORY="${CMAKE_BINARY_DIR}/rendered")
