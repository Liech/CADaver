cmake_minimum_required(VERSION 3.20...3.30)

find_package(Catch2 REQUIRED)

project(CADaverLibrary)
project(CADaverLibraryTest)

find_package(glm REQUIRED)
find_package(nlohmann_json REQUIRED)
if(NOT TARGET Polyglot::Polyglot)
    find_package(Polyglot CONFIG REQUIRED)
endif()
if(NOT DEFINED Polyglot_DIR)
    find_package(Polyglot CONFIG REQUIRED)
endif()
get_filename_component(POLYGLOT_PYTHON_ROOT "${Python3_EXECUTABLE}" DIRECTORY)

file(GLOB_RECURSE ALL_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/CADaverLibrary/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/CADaverLibrary/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/CADaverLibrary/*.md"
)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Source/CADaverLibrary" PREFIX "Source" FILES ${ALL_FILES})

############################################################################
############################################################################
############################################################################

add_executable(CadaverLibraryTest ${ALL_FILES})
add_library(CadaverLibrary ${ALL_FILES})
set_property(TARGET CadaverLibraryTest PROPERTY CXX_STANDARD 20)
set_property(TARGET CadaverLibrary PROPERTY CXX_STANDARD 20)
if(MSVC)
    target_sources(CadaverLibraryTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../utf8.manifest")
endif()

target_link_libraries(CadaverLibraryTest PRIVATE
    CADacomb::CADacomb
    Catch2::Catch2
    glm::glm
    nlohmann_json::nlohmann_json
    Polyglot::Polyglot
)

target_link_libraries(CadaverLibrary PUBLIC
    CADacomb::CADacomb
    glm::glm
    nlohmann_json::nlohmann_json
    Polyglot::Polyglot
)

if(WIN32)
    target_link_libraries(CadaverLibrary PUBLIC ws2_32)
    target_link_libraries(CadaverLibraryTest PRIVATE ws2_32)
endif()

target_include_directories(CadaverLibrary PUBLIC
    ./Source/
    ./Source/CADaverLibrary/
)

target_include_directories(CadaverLibraryTest PUBLIC
    ./Source/
    ./Source/CADaverLibrary/
)

set_property(TARGET CadaverLibraryTest PROPERTY COMPILE_DEFINITIONS ISTESTPROJECT=1)
set_property(TARGET CadaverLibraryTest PROPERTY FOLDER "Tests")

add_custom_command(TARGET CadaverLibraryTest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E env "PYTHON_ROOT=${POLYGLOT_PYTHON_ROOT}"
        "${Python3_EXECUTABLE}" "${Polyglot_DIR}/sync_python.py"
        "${POLYGLOT_PYTHON_ROOT}" "$<TARGET_FILE_DIR:CadaverLibraryTest>/python" numpy
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CadaverLibraryTest>/lua"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${Polyglot_DIR}/sync_lua.py"
        "$<TARGET_FILE_DIR:CadaverLibraryTest>/lua/sync_lua.py"
    COMMAND "${Python3_EXECUTABLE}" "${Polyglot_DIR}/sync_lua.py"
        "$<TARGET_FILE_DIR:CadaverLibraryTest>/lua/modules" --allow-offline kikito/inspect.lua
)

include(CTest)
include(Catch)
catch_discover_tests(CadaverLibraryTest)
