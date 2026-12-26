cmake_minimum_required(VERSION 3.20...3.30)

find_package(Catch2 REQUIRED)

project(CADaverUI)
project(CADaverUITest)

find_package(glm REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(imgui REQUIRED)
find_package(nfd CONFIG REQUIRED)

file(GLOB_RECURSE ALL_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/CADaverUI/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/CADaverUI/*.cpp"
)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Source/CADaverUI" PREFIX "Source" FILES ${ALL_FILES})

############################################################################
############################################################################
############################################################################

add_executable(CadaverUITest ${ALL_FILES})
add_library(CadaverUI ${ALL_FILES})
set_property(TARGET CadaverUITest PROPERTY CXX_STANDARD 20)
set_property(TARGET CadaverUI PROPERTY CXX_STANDARD 20)
if(MSVC)
    target_sources(CadaverUITest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../utf8.manifest")
endif()

target_link_libraries(CadaverUITest PRIVATE
    CadaverClient
    CadaverLibrary
    Catch2::Catch2
    glm::glm
    nlohmann_json::nlohmann_json
    imgui::imgui
    nfd::nfd
)

target_link_libraries(CadaverUI PUBLIC
    CadaverClient
    CadaverLibrary
    glm::glm
    nlohmann_json::nlohmann_json
    imgui::imgui
    nfd::nfd
)

target_include_directories(CadaverUI PUBLIC
    ./Source/
    ./Source/CADaverUI/
)

target_include_directories(CadaverUITest PUBLIC
    ./Source/
    ./Source/CADaverUI/
)

set_property(TARGET CadaverUITest PROPERTY COMPILE_DEFINITIONS ISTESTPROJECT=1)
set_property(TARGET CadaverUITest PROPERTY FOLDER "Tests")

if(NOT TARGET Polyglot::Polyglot OR NOT DEFINED Polyglot_DIR)
    find_package(Polyglot CONFIG REQUIRED)
endif()
get_filename_component(POLYGLOT_PYTHON_ROOT "${Python3_EXECUTABLE}" DIRECTORY)

add_custom_command(TARGET CadaverUITest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E env "PYTHON_ROOT=${POLYGLOT_PYTHON_ROOT}"
        "${Python3_EXECUTABLE}" "${Polyglot_DIR}/sync_python.py"
        "${POLYGLOT_PYTHON_ROOT}" "$<TARGET_FILE_DIR:CadaverUITest>/python" numpy
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CadaverUITest>/lua"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${Polyglot_DIR}/sync_lua.py"
        "$<TARGET_FILE_DIR:CadaverUITest>/lua/sync_lua.py"
    COMMAND "${Python3_EXECUTABLE}" "${Polyglot_DIR}/sync_lua.py"
        "$<TARGET_FILE_DIR:CadaverUITest>/lua/modules" --allow-offline kikito/inspect.lua
)

include(CTest)
include(Catch)
catch_discover_tests(CadaverUITest)
