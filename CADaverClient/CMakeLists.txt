cmake_minimum_required(VERSION 3.20...3.30)

find_package(Catch2 REQUIRED)

project(CADaverClient)
project(CADaverClientTest)

find_package(glm REQUIRED)
find_package(nlohmann_json REQUIRED)
if(NOT TARGET Polyglot::Polyglot OR NOT DEFINED Polyglot_DIR)
    find_package(Polyglot CONFIG REQUIRED)
endif()
get_filename_component(POLYGLOT_PYTHON_ROOT "${Python3_EXECUTABLE}" DIRECTORY)

file(GLOB_RECURSE ALL_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/CADaverClient/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/CADaverClient/*.cpp"
)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Source/CADaverClient" PREFIX "Source" FILES ${ALL_FILES})

############################################################################
############################################################################
############################################################################

add_executable(CadaverClientTest ${ALL_FILES})
add_library(CadaverClient ${ALL_FILES})
set_property(TARGET CadaverClientTest PROPERTY CXX_STANDARD 20)
set_property(TARGET CadaverClient PROPERTY CXX_STANDARD 20)
if(MSVC)
    target_sources(CadaverClientTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../utf8.manifest")
endif()

target_link_libraries(CadaverClientTest PRIVATE
    CadaverLibrary
    Catch2::Catch2
    glm::glm
    nlohmann_json::nlohmann_json
)

target_link_libraries(CadaverClient PUBLIC
    CadaverLibrary
    glm::glm
    nlohmann_json::nlohmann_json
)

target_include_directories(CadaverClient PUBLIC
    ./Source/
)

target_include_directories(CadaverClientTest PUBLIC
    ./Source/
)

set_property(TARGET CadaverClientTest PROPERTY COMPILE_DEFINITIONS ISTESTPROJECT=1)
set_property(TARGET CadaverClientTest PROPERTY FOLDER "Tests")

add_custom_command(TARGET CadaverClientTest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E env "PYTHON_ROOT=${POLYGLOT_PYTHON_ROOT}"
        "${Python3_EXECUTABLE}" "${Polyglot_DIR}/sync_python.py"
        "${POLYGLOT_PYTHON_ROOT}" "$<TARGET_FILE_DIR:CadaverClientTest>/python" numpy
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CadaverClientTest>/lua"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${Polyglot_DIR}/sync_lua.py"
        "$<TARGET_FILE_DIR:CadaverClientTest>/lua/sync_lua.py"
    COMMAND "${Python3_EXECUTABLE}" "${Polyglot_DIR}/sync_lua.py"
        "$<TARGET_FILE_DIR:CadaverClientTest>/lua/modules" --allow-offline kikito/inspect.lua
)

include(CTest)
include(Catch)
catch_discover_tests(CadaverClientTest)
