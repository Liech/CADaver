find_package(Catch2 REQUIRED)

file(GLOB_RECURSE Source_Files CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Source" PREFIX "Source" FILES ${Source_Files})

add_executable(CadaverStaticAnalysisTest
    ${Source_Files}
)

set_property(TARGET CadaverStaticAnalysisTest PROPERTY CXX_STANDARD 20)
set_property(TARGET CadaverStaticAnalysisTest PROPERTY COMPILE_DEFINITIONS 
    ISTESTPROJECT=1
    STATIC_ANALYSIS_TARGET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/.."
)

target_link_libraries(CadaverStaticAnalysisTest PRIVATE
    Catch2::Catch2
)

target_include_directories(CadaverStaticAnalysisTest PUBLIC
    ./Source/
)

set_target_properties(CadaverStaticAnalysisTest PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/../CADaver"
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:CadaverExe>"
    FOLDER "Tests"
)

include(CTest)
include(Catch)
catch_discover_tests(CadaverStaticAnalysisTest
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:CadaverExe>"
)
