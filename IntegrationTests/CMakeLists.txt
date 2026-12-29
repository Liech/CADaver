find_package(Catch2 REQUIRED)

file(GLOB_RECURSE Script_Files CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Scripts/*.py"
    "${CMAKE_CURRENT_SOURCE_DIR}/Scripts/*.lua"
)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Scripts" PREFIX "Scripts" FILES ${Script_Files})

file(GLOB_RECURSE Source_Files CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Source" PREFIX "Source" FILES ${Source_Files})

add_executable(CadaverIntegrationTest
    ${Source_Files}
    ${Script_Files}
)

set_property(TARGET CadaverIntegrationTest PROPERTY CXX_STANDARD 20)
set_property(TARGET CadaverIntegrationTest PROPERTY COMPILE_DEFINITIONS 
    ISTESTPROJECT=1
    INTEGRATION_TEST_SCRIPTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Scripts"
)

target_link_libraries(CadaverIntegrationTest PRIVATE
    Catch2::Catch2
)

target_include_directories(CadaverIntegrationTest PUBLIC
    ./Source/
)

set_target_properties(CadaverIntegrationTest PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/../CADaver"
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:CadaverExe>"
    FOLDER "Tests"
)

set_property(TARGET CadaverIntegrationTest PROPERTY VS_DEBUGGER_ENVIRONMENT 
    "PATH=$<IF:$<CONFIG:Debug>,${CMAKE_CURRENT_SOURCE_DIR}/../../out/vcpkg_installed/x64-windows/debug/bin,${CMAKE_CURRENT_SOURCE_DIR}/../../out/vcpkg_installed/x64-windows/bin>;$<IF:$<CONFIG:Debug>,${CMAKE_BINARY_DIR}/vcpkg_installed/x64-windows/debug/bin,${CMAKE_BINARY_DIR}/vcpkg_installed/x64-windows/bin>;%PATH%"
)

add_dependencies(CadaverIntegrationTest CadaverExe)

add_custom_command(TARGET CadaverIntegrationTest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/Data"
        "$<TARGET_FILE_DIR:CadaverIntegrationTest>/IntegrationTestData"
)


include(CTest)
include(Catch)
catch_discover_tests(CadaverIntegrationTest
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:CadaverExe>"
)
