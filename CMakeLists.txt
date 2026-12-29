cmake_minimum_required(VERSION 3.20...3.30)
project(Solution)

if(NOT DEFINED Python3_EXECUTABLE)
    if(WIN32)
        find_program(Python3_EXECUTABLE NAMES python python3 PATHS
            "$ENV{LOCALAPPDATA}/Programs/Python/Python313"
            "$ENV{LOCALAPPDATA}/Programs/Python/Python312"
            "$ENV{LOCALAPPDATA}/Programs/Python/Python311"
            "C:/msys64/mingw64/bin"
            NO_DEFAULT_PATH
        )
    endif()
    if(NOT Python3_EXECUTABLE)
        find_program(Python3_EXECUTABLE NAMES python3 python REQUIRED)
    endif()
endif()

set(GODOTCPP_USE_STATIC_CPP OFF CACHE BOOL "Use dynamic CRT" FORCE)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL" CACHE STRING "" FORCE)

if(NOT TARGET CADacomb::CADacomb)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../CADacomb/CMakeLists.txt")
        add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../CADacomb" "${CMAKE_CURRENT_BINARY_DIR}/CADacomb")
    else()
        find_package(CADacomb CONFIG REQUIRED)
    endif()
endif()

enable_testing()

add_subdirectory(CADaver)
add_subdirectory(CADaverLibrary)
add_subdirectory(CADaverClient)
add_subdirectory(CADaverUI)
add_subdirectory(IntegrationTests)
add_subdirectory(StaticAnalysisTests)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set_property(GLOBAL PROPERTY PREDEFINED_TARGETS_FOLDER "CMake")
    foreach(_ctest_target Continuous Experimental Nightly NightlyMemoryCheck)
        if(TARGET ${_ctest_target})
            set_property(TARGET ${_ctest_target} PROPERTY FOLDER "CMake/CTest")
        endif()
    endforeach()
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT CadaverExe)
endif()
