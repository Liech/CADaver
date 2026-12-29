cmake_minimum_required(VERSION 2.8...3.20)
project(CadaverExe)

find_package(nlohmann_json REQUIRED)
find_package(glm REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(imgui REQUIRED)
find_package(imguizmo CONFIG REQUIRED)
if(NOT TARGET Vulcant::Vulcant)
    find_package(Vulcant CONFIG REQUIRED)
endif()
if(DEFINED Vulcant_DIR AND EXISTS "${Vulcant_DIR}/ShaderLibrary")
    set(VULCANT_SHADER_LIBRARY_DIR "${Vulcant_DIR}/ShaderLibrary")
else()
    set(VULCANT_SHADER_LIBRARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../Vulcant/VulcantToolkit/Shaders/ShaderLibrary")
endif()
if(NOT TARGET Polyglot::Polyglot OR NOT DEFINED Polyglot_DIR)
    find_package(Polyglot CONFIG REQUIRED)
endif()
get_filename_component(POLYGLOT_PYTHON_ROOT "${Python3_EXECUTABLE}" DIRECTORY)

file(GLOB_RECURSE Source_Files CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Source" PREFIX "Source" FILES ${Source_Files})

find_program(SLANG_COMPILER NAMES slangc slangc.exe PATH_SUFFIXES tools/shader-slang REQUIRED)

set(SHADER_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated_shaders")
file(MAKE_DIRECTORY ${SHADER_GEN_DIR})
set(GENERATED_SHADER_HEADERS "")

file(GLOB_RECURSE Shader_Files CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/*.slang"
)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Shaders" PREFIX "Shaders" FILES ${Shader_Files})

set(Shader_Dependencies "")
foreach(CANDIDATE_SHADER ${Shader_Files})
    if(NOT CANDIDATE_SHADER MATCHES "\\.exe\\.slang$")
        list(APPEND Shader_Dependencies "${CANDIDATE_SHADER}")
    endif()
endforeach()

foreach(SHADER_FILE ${Shader_Files})
    if(SHADER_FILE MATCHES "\\.exe\\.slang$")
        file(RELATIVE_PATH REL_PATH "${CMAKE_CURRENT_SOURCE_DIR}/Shaders" "${SHADER_FILE}")

        get_filename_component(REL_DIR "${REL_PATH}" DIRECTORY)
        string(REPLACE ".exe.slang" "" BASE_NAME "${REL_PATH}")
        get_filename_component(FILE_NAME_WE "${BASE_NAME}" NAME)

        set(SUB_DIR "${SHADER_GEN_DIR}/${REL_DIR}")
        set(OUTPUT_HEADER "${SUB_DIR}/${FILE_NAME_WE}.h")

        file(MAKE_DIRECTORY "${SUB_DIR}")

        set(STAGE_FLAG "")
        if(SHADER_FILE MATCHES "_vert\\.exe\\.slang$")
            set(STAGE_FLAG "-stage" "vertex")
        elseif(SHADER_FILE MATCHES "_frag\\.exe\\.slang$")
            set(STAGE_FLAG "-stage" "fragment")
        elseif(SHADER_FILE MATCHES "_comp\\.exe\\.slang$")
            set(STAGE_FLAG "-stage" "compute")
        endif()

        add_custom_command(
            OUTPUT "${OUTPUT_HEADER}"
            COMMAND "${SLANG_COMPILER}" "${SHADER_FILE}"
                    -target spirv
                    -entry main
                    ${STAGE_FLAG}
                    -profile spirv_1_3
                    -source-embed-style u32
                    -source-embed-language cpp
                    -source-embed-name "${FILE_NAME_WE}_spirv"
                    -o "${OUTPUT_HEADER}"
                    -I "${CMAKE_CURRENT_SOURCE_DIR}/Shaders"
                    -I "${VULCANT_SHADER_LIBRARY_DIR}"
            DEPENDS "${SHADER_FILE}" ${Shader_Dependencies}
            COMMENT "Compiling Slang Entry Point: ${REL_PATH}"
            VERBATIM
        )

        list(APPEND GENERATED_SHADER_HEADERS "${OUTPUT_HEADER}")
    endif()
endforeach()

set(ALL_FILES
    ${Source_Files}
    ${Shader_Files}
    ${GENERATED_SHADER_HEADERS}
)

add_executable(CadaverExe WIN32 ${ALL_FILES})
set_property(TARGET CadaverExe PROPERTY CXX_STANDARD 20)
if(MSVC)
    target_sources(CadaverExe PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../utf8.manifest")
endif()

target_link_libraries(CadaverExe
    glm::glm
    nlohmann_json::nlohmann_json
    CADacomb::CADacombRender
    CadaverClient
    CadaverLibrary
    CadaverUI
    Vulcant::Vulcant
    Vulcant::VulcantToolkit
    imgui::imgui
    imguizmo::imguizmo
    glfw
)

target_include_directories(CadaverExe PUBLIC 
    ./Source/
    ${SHADER_GEN_DIR}/
)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT CadaverExe)

set(CADAVER_VCPKG_COPY_COMMANDS "")
if(WIN32)
    list(APPEND CADAVER_VCPKG_COPY_COMMANDS
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "$<IF:$<CONFIG:Debug>,${CMAKE_BINARY_DIR}/vcpkg_installed/x64-windows/debug/bin,${CMAKE_BINARY_DIR}/vcpkg_installed/x64-windows/bin>"
            $<TARGET_FILE_DIR:CadaverExe>
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "$<IF:$<CONFIG:Debug>,${CMAKE_CURRENT_SOURCE_DIR}/../out/vcpkg_installed/x64-windows/debug/bin,${CMAKE_CURRENT_SOURCE_DIR}/../out/vcpkg_installed/x64-windows/bin>"
            $<TARGET_FILE_DIR:CadaverExe>
    )
endif()

add_custom_command(TARGET CadaverExe POST_BUILD
    ${CADAVER_VCPKG_COPY_COMMANDS}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/../about.txt"
        "$<TARGET_FILE_DIR:CadaverExe>/about.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/../Licenses"
        "$<TARGET_FILE_DIR:CadaverExe>/Licenses"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/../about.txt"
        "${CMAKE_CURRENT_BINARY_DIR}/about.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/../Licenses"
        "${CMAKE_CURRENT_BINARY_DIR}/Licenses"
    COMMAND ${CMAKE_COMMAND} -E env "PYTHON_ROOT=${POLYGLOT_PYTHON_ROOT}"
        "${Python3_EXECUTABLE}" "${Polyglot_DIR}/sync_python.py"
        "${POLYGLOT_PYTHON_ROOT}" "$<TARGET_FILE_DIR:CadaverExe>/python" numpy
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CadaverExe>/lua"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${Polyglot_DIR}/sync_lua.py"
        "$<TARGET_FILE_DIR:CadaverExe>/lua/sync_lua.py"
    COMMAND "${Python3_EXECUTABLE}" "${Polyglot_DIR}/sync_lua.py"
        "$<TARGET_FILE_DIR:CadaverExe>/lua/modules" --allow-offline kikito/inspect.lua
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/../CADaverUI/Icons"
        "$<TARGET_FILE_DIR:CadaverExe>/Icons"
)

set_property(TARGET CadaverExe PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:CadaverExe>")
set_property(TARGET CadaverExe PROPERTY VS_DEBUGGER_ENVIRONMENT 
    "PATH=$<IF:$<CONFIG:Debug>,${CMAKE_CURRENT_SOURCE_DIR}/../out/vcpkg_installed/x64-windows/debug/bin,${CMAKE_CURRENT_SOURCE_DIR}/../out/vcpkg_installed/x64-windows/bin>;$<IF:$<CONFIG:Debug>,${CMAKE_BINARY_DIR}/vcpkg_installed/x64-windows/debug/bin,${CMAKE_BINARY_DIR}/vcpkg_installed/x64-windows/bin>;%PATH%"
)
