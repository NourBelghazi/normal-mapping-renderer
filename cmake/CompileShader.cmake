# The Windows SDK ships dxc.exe next to dxil.dll, which signs the bytecode.
# D3D12 rejects unsigned shaders outside of developer mode.
find_program(DXC_EXECUTABLE dxc
    HINTS "$ENV{WindowsSdkVerBinPath}/x64"
    NO_DEFAULT_PATH
    REQUIRED)

# Compiles one stage of an HLSL file to <bin>/shaders/<name>.<stage>.cso.
# Each file holds both stages, with entry points vertexMain and pixelMain.
function(compile_shader target source stage)
    if(stage STREQUAL "vertex")
        set(profile vs_6_0)
    elseif(stage STREQUAL "pixel")
        set(profile ps_6_0)
    else()
        message(FATAL_ERROR "Unknown shader stage: ${stage}")
    endif()

    cmake_path(GET source STEM name)
    set(output ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/shaders/${name}.${stage}.cso)

    # Embedded debug information lets PIX show the HLSL source.
    add_custom_command(
        OUTPUT ${output}
        COMMAND ${DXC_EXECUTABLE} -nologo -WX -T ${profile} -E ${stage}Main
                -Zi -Qembed_debug $<$<CONFIG:Debug>:-Od>
                -Fo ${output} ${CMAKE_CURRENT_SOURCE_DIR}/${source}
        DEPENDS ${source}
        COMMENT "Compiling ${source} (${stage})"
        VERBATIM)
    target_sources(${target} PRIVATE ${output})
endfunction()
