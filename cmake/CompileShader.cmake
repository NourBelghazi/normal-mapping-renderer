# The Windows SDK ships dxc.exe next to dxil.dll, which signs the bytecode.
# D3D12 rejects unsigned shaders outside of developer mode.
find_program(DXC_EXECUTABLE dxc
    HINTS "$ENV{WindowsSdkVerBinPath}/x64"
    NO_DEFAULT_PATH
    REQUIRED)

# Compiles each listed entry point to <bin>/shaders/<file name>.<entry point>.cso.
# Usage: compile_shader(<target> <file> VERTEX <entry points...> PIXEL <entry points...>)
function(compile_shader target source)
    cmake_parse_arguments(PARSE_ARGV 2 ENTRY "" "" "VERTEX;PIXEL")
    foreach(entry IN LISTS ENTRY_VERTEX)
        compile_entry_point(${target} ${source} ${entry} vs_6_0)
    endforeach()
    foreach(entry IN LISTS ENTRY_PIXEL)
        compile_entry_point(${target} ${source} ${entry} ps_6_0)
    endforeach()
endfunction()

function(compile_entry_point target source entry profile)
    cmake_path(GET source STEM name)
    set(output ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/shaders/${name}.${entry}.cso)
    # Embedded debug information lets PIX show the HLSL source.
    add_custom_command(
        OUTPUT ${output}
        COMMAND ${DXC_EXECUTABLE} -nologo -WX -HV 2021 -T ${profile} -E ${entry}
                -Zi -Qembed_debug $<$<CONFIG:Debug>:-Od>
                -Fo ${output} ${CMAKE_CURRENT_SOURCE_DIR}/${source}
        DEPENDS ${source}
        COMMENT "Compiling ${source} (${entry})"
        COMMAND_EXPAND_LISTS
        VERBATIM)
    target_sources(${target} PRIVATE ${output})
endfunction()
