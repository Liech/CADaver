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
find_package(Polyglot CONFIG REQUIRED)
get_filename_component(POLYGLOT_PYTHON_ROOT "${Python3_EXECUTABLE}" DIRECTORY)

set(Source_Files
    "Source/main.cpp"
    "Source/Cadaver.h"
    "Source/Cadaver.cpp"
    "Source/CommandLineArgs.h"
    "Source/CommandLineArgs.cpp"
    "Source/HeadlessScriptRunner.h"
    "Source/HeadlessScriptRunner.cpp"
)
source_group("Source" FILES ${Source_Files})

set(MCP_Files
    "Source/MCP/HeadlessMcpRunner.h"
    "Source/MCP/HeadlessMcpRunner.cpp"
    "Source/MCP/InteractiveMcpRunner.h"
    "Source/MCP/InteractiveMcpRunner.cpp"
)
source_group("Source/MCP" FILES ${MCP_Files})

find_program(SLANG_COMPILER NAMES slangc slangc.exe PATH_SUFFIXES tools/shader-slang REQUIRED)

set(SHADER_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated_shaders")
file(MAKE_DIRECTORY ${SHADER_GEN_DIR})
set(GENERATED_SHADER_HEADERS "")

set(Shader_Files
    "Shaders/Triangulation/SurfaceModifier.slang"
    "Shaders/Triangulation/DefaultSurfaceModifier.slang"
    "Shaders/Triangulation/IndexedFaceColorModifier.slang"
    "Shaders/Triangulation/TexturedSurfaceModifier.slang"
    "Shaders/Triangulation/TriangulationCore.slang"
    "Shaders/Triangulation/Triangulation_vert.exe.slang"
    "Shaders/Triangulation/Triangulation_Default_frag.exe.slang"
    "Shaders/Triangulation/Triangulation_IndexedFaceColor_frag.exe.slang"
    "Shaders/Triangulation/Triangulation_Textured_frag.exe.slang"
    "Shaders/Cad/CadOutline_vert.exe.slang"
    "Shaders/Cad/CadOutline_frag.exe.slang"
    "Shaders/Texture/TextureQuad_vert.exe.slang"
    "Shaders/Texture/TextureQuad_frag.exe.slang"
    "Shaders/Selection/SelectionMask_frag.exe.slang"
    "Shaders/Selection/SelectionMaskClear_comp.exe.slang"
    "Shaders/Selection/SelectionOutline_comp.exe.slang"
)
source_group("Shaders" FILES ${Shader_Files})

set(Shader_Dependencies
    "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/Triangulation/SurfaceModifier.slang"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/Triangulation/DefaultSurfaceModifier.slang"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/Triangulation/IndexedFaceColorModifier.slang"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/Triangulation/TexturedSurfaceModifier.slang"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/Triangulation/TriangulationCore.slang"
)

foreach(SHADER_FILE ${Shader_Files})
    if(SHADER_FILE MATCHES "\\.exe\\.slang$")
        set(ABS_SHADER_PATH "${CMAKE_CURRENT_SOURCE_DIR}/${SHADER_FILE}")
        file(RELATIVE_PATH REL_PATH "${CMAKE_CURRENT_SOURCE_DIR}/Shaders" "${ABS_SHADER_PATH}")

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
            COMMAND "${SLANG_COMPILER}" "${ABS_SHADER_PATH}"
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
            DEPENDS "${ABS_SHADER_PATH}" ${Shader_Dependencies}
            COMMENT "Compiling Slang Entry Point: ${REL_PATH}"
            VERBATIM
        )

        list(APPEND GENERATED_SHADER_HEADERS "${OUTPUT_HEADER}")
    endif()
endforeach()

set(Rendering_Files
    "Source/Rendering/Renderer.h"
    "Source/Rendering/Renderer.cpp"
    "Source/Rendering/AssetRenderer.h"
    "Source/Rendering/AssetRenderer.cpp"
    "Source/Rendering/AssetRenderFactory.h"
    "Source/Rendering/AssetRenderFactory.cpp"
    "Source/Rendering/AssetMeshParams.h"
    "Source/Rendering/AssetMeshParams.cpp"
    "Source/Rendering/AssetOutlineParams.h"
    "Source/Rendering/AssetOutlineParams.cpp"
)
source_group("Source/Rendering" FILES ${Rendering_Files})

set(Rendering_Asset_Files
    "Source/Rendering/Asset/CurveAssetRenderer.h"
    "Source/Rendering/Asset/CurveAssetRenderer.cpp"
    "Source/Rendering/Asset/JointAssetRenderer.h"
    "Source/Rendering/Asset/JointAssetRenderer.cpp"
    "Source/Rendering/Asset/NodeAssetRenderer.h"
    "Source/Rendering/Asset/NodeAssetRenderer.cpp"
    "Source/Rendering/Asset/SdfAssetRenderer.h"
    "Source/Rendering/Asset/SdfAssetRenderer.cpp"
    "Source/Rendering/Asset/StepAssetRenderer.h"
    "Source/Rendering/Asset/StepAssetRenderer.cpp"
    "Source/Rendering/Asset/TextureAssetRenderer.h"
    "Source/Rendering/Asset/TextureAssetRenderer.cpp"
    "Source/Rendering/Asset/TriangulationAssetRenderer.h"
    "Source/Rendering/Asset/TriangulationAssetRenderer.cpp"
    "Source/Rendering/Asset/VectorGraphicsAssetRenderer.h"
    "Source/Rendering/Asset/VectorGraphicsAssetRenderer.cpp"
    "Source/Rendering/Asset/VoxelAsset1BitRenderer.h"
    "Source/Rendering/Asset/VoxelAsset1BitRenderer.cpp"
    "Source/Rendering/Asset/VoxelAsset8BitRenderer.h"
    "Source/Rendering/Asset/VoxelAsset8BitRenderer.cpp"
)
source_group("Source/Rendering/Asset" FILES ${Rendering_Asset_Files})

set(Rendering_Asset_Curve_Files
    "Source/Rendering/Asset/Curve/SplitCurveAssetRenderer.h"
    "Source/Rendering/Asset/Curve/SplitCurveAssetRenderer.cpp"
)
source_group("Source/Rendering/Asset/Curve" FILES ${Rendering_Asset_Curve_Files})

set(Rendering_Overlay_Files
    "Source/Rendering/Overlay/CadExtrudePreviewFaceCache.h"
    "Source/Rendering/Overlay/CadExtrudePreviewFaceCache.cpp"
    "Source/Rendering/Overlay/CadExtrudePreviewRenderer.h"
    "Source/Rendering/Overlay/CadExtrudePreviewRenderer.cpp"
    "Source/Rendering/Overlay/CadExtrudePreviewState.h"
    "Source/Rendering/Overlay/CadExtrudePreviewState.cpp"
    "Source/Rendering/Overlay/SelectionOutlineRenderer.h"
    "Source/Rendering/Overlay/SelectionOutlineRenderer.cpp"
    "Source/Rendering/Overlay/SkeletonOverlayRenderer.h"
    "Source/Rendering/Overlay/SkeletonOverlayRenderer.cpp"
)
source_group("Source/Rendering/Overlay" FILES ${Rendering_Overlay_Files})

set(Rendering_Triangulation_Files
    "Source/Rendering/Triangulation/TriangulationSurfaceModule.h"
    "Source/Rendering/Triangulation/TriangulationSurfaceModule.cpp"
    "Source/Rendering/Triangulation/DefaultSurfaceModule.h"
    "Source/Rendering/Triangulation/DefaultSurfaceModule.cpp"
    "Source/Rendering/Triangulation/IndexedFaceColorModule.h"
    "Source/Rendering/Triangulation/IndexedFaceColorModule.cpp"
    "Source/Rendering/Triangulation/TexturedSurfaceModule.h"
    "Source/Rendering/Triangulation/TexturedSurfaceModule.cpp"
)
source_group("Source/Rendering/Triangulation" FILES ${Rendering_Triangulation_Files})

set(UI_Component_Files
    "Source/UI/Component/ViewCubeWidget.h"
    "Source/UI/Component/ViewCubeWidget.cpp"
)
source_group("Source/UI/Component" FILES ${UI_Component_Files})

set(UI_ViewCube_Files
    "Source/UI/ViewCube/ViewCubeHomeMenuEntry.h"
    "Source/UI/ViewCube/ViewCubeHomeMenuEntry.cpp"
    "Source/UI/ViewCube/ViewCubeRollCounterClockwiseMenuEntry.h"
    "Source/UI/ViewCube/ViewCubeRollCounterClockwiseMenuEntry.cpp"
    "Source/UI/ViewCube/ViewCubeRollClockwiseMenuEntry.h"
    "Source/UI/ViewCube/ViewCubeRollClockwiseMenuEntry.cpp"
    "Source/UI/ViewCube/ViewCubeToggleOrthographicMenuEntry.h"
    "Source/UI/ViewCube/ViewCubeToggleOrthographicMenuEntry.cpp"
    "Source/UI/ViewCube/ViewCubeRotateUpMenuEntry.h"
    "Source/UI/ViewCube/ViewCubeRotateUpMenuEntry.cpp"
    "Source/UI/ViewCube/ViewCubeRotateDownMenuEntry.h"
    "Source/UI/ViewCube/ViewCubeRotateDownMenuEntry.cpp"
    "Source/UI/ViewCube/ViewCubeRotateLeftMenuEntry.h"
    "Source/UI/ViewCube/ViewCubeRotateLeftMenuEntry.cpp"
    "Source/UI/ViewCube/ViewCubeRotateRightMenuEntry.h"
    "Source/UI/ViewCube/ViewCubeRotateRightMenuEntry.cpp"
)
source_group("Source/UI/ViewCube" FILES ${UI_ViewCube_Files})

set(UI_ContextMenu_Files
    "Source/UI/ContextMenu/AssetContextMenu.h"
    "Source/UI/ContextMenu/AssetContextMenu.cpp"
    "Source/UI/ContextMenu/AssetContextMenuFactory.h"
    "Source/UI/ContextMenu/AssetContextMenuFactory.cpp"
    "Source/UI/ContextMenu/AssetContextMenuRenderer.h"
    "Source/UI/ContextMenu/AssetContextMenuRenderer.cpp"
)
source_group("Source/UI/ContextMenu" FILES ${UI_ContextMenu_Files})

set(UI_ContextMenu_Asset_Files
    "Source/UI/ContextMenu/Asset/CadAssetContextMenu.h"
    "Source/UI/ContextMenu/Asset/CadAssetContextMenu.cpp"
    "Source/UI/ContextMenu/Asset/JointAssetContextMenu.h"
    "Source/UI/ContextMenu/Asset/JointAssetContextMenu.cpp"
    "Source/UI/ContextMenu/Asset/SdfAssetContextMenu.h"
    "Source/UI/ContextMenu/Asset/SdfAssetContextMenu.cpp"
    "Source/UI/ContextMenu/Asset/TextureAssetContextMenu.h"
    "Source/UI/ContextMenu/Asset/TextureAssetContextMenu.cpp"
    "Source/UI/ContextMenu/Asset/TriangulationAssetContextMenu.h"
    "Source/UI/ContextMenu/Asset/TriangulationAssetContextMenu.cpp"
    "Source/UI/ContextMenu/Asset/VectorGraphicsAssetContextMenu.h"
    "Source/UI/ContextMenu/Asset/VectorGraphicsAssetContextMenu.cpp"
    "Source/UI/ContextMenu/Asset/VoxelAsset1BitContextMenu.h"
    "Source/UI/ContextMenu/Asset/VoxelAsset1BitContextMenu.cpp"
    "Source/UI/ContextMenu/Asset/VoxelAsset8BitContextMenu.h"
    "Source/UI/ContextMenu/Asset/VoxelAsset8BitContextMenu.cpp"
)
source_group("Source/UI/ContextMenu/Asset" FILES ${UI_ContextMenu_Asset_Files})

set(UI_ContextMenu_SubObject_Files
    "Source/UI/ContextMenu/SubObject/SubObjectContextMenu.h"
    "Source/UI/ContextMenu/SubObject/SubObjectContextMenu.cpp"
    "Source/UI/ContextMenu/SubObject/SubObjectContextMenuFactory.h"
    "Source/UI/ContextMenu/SubObject/SubObjectContextMenuFactory.cpp"
    "Source/UI/ContextMenu/SubObject/CadFaceSubObjectContextMenu.h"
    "Source/UI/ContextMenu/SubObject/CadFaceSubObjectContextMenu.cpp"
)
source_group("Source/UI/ContextMenu/SubObject" FILES ${UI_ContextMenu_SubObject_Files})

set(UI_Gizmo_Files
    "Source/UI/Gizmo/GizmoMode.h"
    "Source/UI/Gizmo/GizmoOverlay.h"
    "Source/UI/Gizmo/GizmoOverlay.cpp"
    "Source/UI/Gizmo/AssetGizmoController.h"
    "Source/UI/Gizmo/AssetGizmoController.cpp"
    "Source/UI/Gizmo/CadExtrudeOverlayAction.h"
    "Source/UI/Gizmo/CadExtrudeGizmoOverlay.h"
    "Source/UI/Gizmo/CadExtrudeGizmoOverlay.cpp"
    "Source/UI/Gizmo/CadExtrudeGizmoController.h"
    "Source/UI/Gizmo/CadExtrudeGizmoController.cpp"
    "Source/UI/Gizmo/CurvePointGizmoController.h"
    "Source/UI/Gizmo/CurvePointGizmoController.cpp"
    "Source/UI/Gizmo/CurvePortGizmoController.h"
    "Source/UI/Gizmo/CurvePortGizmoController.cpp"
)
source_group("Source/UI/Gizmo" FILES ${UI_Gizmo_Files})

set(UI_Curve_Files
    "Source/UI/Curve/CurveDrawPlane.h"
    "Source/UI/Curve/CurveDrawOverlayAction.h"
    "Source/UI/Curve/CurveDrawOverlay.h"
    "Source/UI/Curve/CurveDrawOverlay.cpp"
    "Source/UI/Curve/CurveDrawController.h"
    "Source/UI/Curve/CurveDrawController.cpp"
    "Source/UI/Curve/DrawCurveMenuEntry.h"
    "Source/UI/Curve/DrawCurveMenuEntry.cpp"
)
source_group("Source/UI/Curve" FILES ${UI_Curve_Files})

set(UI_Menu_Files
    "Source/UI/Menu/CommandRateCounter.h"
    "Source/UI/Menu/CommandRateCounter.cpp"
    "Source/UI/Menu/TopMenu.h"
    "Source/UI/Menu/TopMenu.cpp"
)
source_group("Source/UI/Menu" FILES ${UI_Menu_Files})

set(Camera_Files
    "Source/Camera/CameraController.h"
    "Source/Camera/CameraController.cpp"
    "Source/Camera/ViewController.h"
    "Source/Camera/ViewController.cpp"
)
source_group("Source/Camera" FILES ${Camera_Files})

set(Picking_Files
    "Source/Picking/SelectionRectOverlay.h"
    "Source/Picking/SelectionRectOverlay.cpp"
    "Source/Picking/ViewportPickingController.h"
    "Source/Picking/ViewportPickingController.cpp"
)
source_group("Source/Picking" FILES ${Picking_Files})

set(Commands_Files
    "Source/Commands/CaptureScreenshotCommand.h"
    "Source/Commands/CaptureScreenshotCommand.cpp"
)
source_group("Source/Commands" FILES ${Commands_Files})

set(ALL_FILES
    ${Source_Files}
    ${Commands_Files}
    ${MCP_Files}
    ${Camera_Files}
    ${Picking_Files}
    ${Rendering_Files}
    ${Rendering_Asset_Files}
    ${Rendering_Asset_Curve_Files}
    ${Rendering_Overlay_Files}
    ${Rendering_Triangulation_Files}
    ${UI_Menu_Files}
    ${UI_Component_Files}
    ${UI_ViewCube_Files}
    ${UI_ContextMenu_Files}
    ${UI_ContextMenu_Asset_Files}
    ${UI_ContextMenu_SubObject_Files}
    ${UI_Gizmo_Files}
    ${UI_Curve_Files}
    ${Shader_Files}
    ${GENERATED_SHADER_HEADERS}
)

add_executable(CadaverExe WIN32 ${ALL_FILES})
set_property(TARGET CadaverExe PROPERTY CXX_STANDARD 20)

target_link_libraries(CadaverExe
    glm::glm
    nlohmann_json::nlohmann_json
    CADacombRender
    CadaverLibrary
    CadaverUI
    Vulcant::Vulcant
    VulcantToolkit
    imgui::imgui
    imguizmo::imguizmo
    glfw
)

target_include_directories(CadaverExe PUBLIC 
    ./Source/
    ${SHADER_GEN_DIR}/
)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT CadaverExe)

add_custom_command(TARGET CadaverExe POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "$<IF:$<CONFIG:Debug>,${CMAKE_BINARY_DIR}/vcpkg_installed/x64-windows/debug/bin,${CMAKE_BINARY_DIR}/vcpkg_installed/x64-windows/bin>"
        $<TARGET_FILE_DIR:CadaverExe>
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "$<IF:$<CONFIG:Debug>,${CMAKE_CURRENT_SOURCE_DIR}/../out/vcpkg_installed/x64-windows/debug/bin,${CMAKE_CURRENT_SOURCE_DIR}/../out/vcpkg_installed/x64-windows/bin>"
        $<TARGET_FILE_DIR:CadaverExe>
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
