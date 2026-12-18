cmake_minimum_required(VERSION 3.20...3.30)

find_package(Catch2 REQUIRED)

project(CADaverUI)
project(CADaverUITest)

find_package(glm REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(imgui REQUIRED)
find_package(nfd CONFIG REQUIRED)

set(Source_Files
    "Source/CADaverUI/testMain.cpp"
)
source_group("Source" FILES ${Source_Files})

set(Snapshot_Files
    "Source/CADaverUI/Snapshot/ProjectSnapshotCache.h"
    "Source/CADaverUI/Snapshot/ProjectSnapshotCache.cpp"
)
source_group("Source/Snapshot" FILES ${Snapshot_Files})

set(Component_Files
    "Source/CADaverUI/Component/AssetComboBox.h"
    "Source/CADaverUI/Component/AssetComboBox.cpp"
    "Source/CADaverUI/Component/LoadFileDialog.h"
    "Source/CADaverUI/Component/LoadFileDialog.cpp"
    "Source/CADaverUI/Component/SaveFileDialog.h"
    "Source/CADaverUI/Component/SaveFileDialog.cpp"
    "Source/CADaverUI/Component/VoxelResolutionComboBox.h"
    "Source/CADaverUI/Component/VoxelResolutionComboBox.cpp"
)
source_group("Source/Component" FILES ${Component_Files})

set(Windows_Files
    "Source/CADaverUI/Windows/Window.h"
    "Source/CADaverUI/Windows/Window.cpp"
    "Source/CADaverUI/Windows/Windows.h"
    "Source/CADaverUI/Windows/Windows.cpp"
    "Source/CADaverUI/Windows/WindowFactory.h"
    "Source/CADaverUI/Windows/WindowFactory.cpp"
)
source_group("Source/Windows" FILES ${Windows_Files})

set(Windows_About_Files
    "Source/CADaverUI/Windows/About/AboutWindow.h"
    "Source/CADaverUI/Windows/About/AboutWindow.cpp"
    "Source/CADaverUI/Windows/About/CommandsInfoWindow.h"
    "Source/CADaverUI/Windows/About/CommandsInfoWindow.cpp"
    "Source/CADaverUI/Windows/About/ConceptsInfoWindow.h"
    "Source/CADaverUI/Windows/About/ConceptsInfoWindow.cpp"
    "Source/CADaverUI/Windows/About/WindowsInfoWindow.h"
    "Source/CADaverUI/Windows/About/WindowsInfoWindow.cpp"
)
source_group("Source/Windows/About" FILES ${Windows_About_Files})

set(Windows_Conversion_Cad_Files
    "Source/CADaverUI/Windows/Conversion/Cad/CadToStlConversionModal.h"
    "Source/CADaverUI/Windows/Conversion/Cad/CadToStlConversionModal.cpp"
    "Source/CADaverUI/Windows/Conversion/Cad/CadToSvoConversionModal.h"
    "Source/CADaverUI/Windows/Conversion/Cad/CadToSvoConversionModal.cpp"
    "Source/CADaverUI/Windows/Conversion/Cad/ConvertClusteringToCadWindow.h"
    "Source/CADaverUI/Windows/Conversion/Cad/ConvertClusteringToCadWindow.cpp"
    "Source/CADaverUI/Windows/Conversion/Cad/ConvertStlToCadWindow.h"
    "Source/CADaverUI/Windows/Conversion/Cad/ConvertStlToCadWindow.cpp"
    "Source/CADaverUI/Windows/Conversion/Cad/DefaultCadConversion.h"
    "Source/CADaverUI/Windows/Conversion/Cad/DefaultCadConversion.cpp"
)
source_group("Source/Windows/Conversion/Cad" FILES ${Windows_Conversion_Cad_Files})

set(Windows_Conversion_Svo_Files
    "Source/CADaverUI/Windows/Conversion/Svo/StlToSvoConversionModal.h"
    "Source/CADaverUI/Windows/Conversion/Svo/StlToSvoConversionModal.cpp"
    "Source/CADaverUI/Windows/Conversion/Svo/SvoToStlConversionModal.h"
    "Source/CADaverUI/Windows/Conversion/Svo/SvoToStlConversionModal.cpp"
    "Source/CADaverUI/Windows/Conversion/Svo/SvoToStlMarchingCubesConversionModal.h"
    "Source/CADaverUI/Windows/Conversion/Svo/SvoToStlMarchingCubesConversionModal.cpp"
    "Source/CADaverUI/Windows/Conversion/Svo/SvoToStlSurfaceNetsConversionModal.h"
    "Source/CADaverUI/Windows/Conversion/Svo/SvoToStlSurfaceNetsConversionModal.cpp"
)
source_group("Source/Windows/Conversion/Svo" FILES ${Windows_Conversion_Svo_Files})

set(Windows_Conversion_Sdf_Files
    "Source/CADaverUI/Windows/Conversion/Sdf/SdfToStlConversionModal.h"
    "Source/CADaverUI/Windows/Conversion/Sdf/SdfToStlConversionModal.cpp"
    "Source/CADaverUI/Windows/Conversion/Sdf/SdfToSvoConversionModal.h"
    "Source/CADaverUI/Windows/Conversion/Sdf/SdfToSvoConversionModal.cpp"
)
source_group("Source/Windows/Conversion/Sdf" FILES ${Windows_Conversion_Sdf_Files})

set(Windows_Generator_Files
    "Source/CADaverUI/Windows/Generator/BaseShapeGeneratorWindow.h"
    "Source/CADaverUI/Windows/Generator/BaseShapeGeneratorWindow.cpp"
    "Source/CADaverUI/Windows/Generator/FunctionAssetTargetType.h"
    "Source/CADaverUI/Windows/Generator/FunctionAssetGeneratorWindow.h"
    "Source/CADaverUI/Windows/Generator/FunctionAssetGeneratorWindow.cpp"
    "Source/CADaverUI/Windows/Generator/LandscapeGeneratorWindow.h"
    "Source/CADaverUI/Windows/Generator/LandscapeGeneratorWindow.cpp"
)
source_group("Source/Windows/Generator" FILES ${Windows_Generator_Files})

set(Windows_Geometry_Files
    "Source/CADaverUI/Windows/Geometry/CalculateConnectedComponentsWindow.h"
    "Source/CADaverUI/Windows/Geometry/CalculateConnectedComponentsWindow.cpp"
    "Source/CADaverUI/Windows/Geometry/ClusterByNormalWindow.h"
    "Source/CADaverUI/Windows/Geometry/ClusterByNormalWindow.cpp"
    "Source/CADaverUI/Windows/Geometry/ExtrudeCadFacesWindow.h"
    "Source/CADaverUI/Windows/Geometry/ExtrudeCadFacesWindow.cpp"
    "Source/CADaverUI/Windows/Geometry/SimplifyMeshWindow.h"
    "Source/CADaverUI/Windows/Geometry/SimplifyMeshWindow.cpp"
)
source_group("Source/Windows/Geometry" FILES ${Windows_Geometry_Files})

set(Windows_IO_Files
    "Source/CADaverUI/Windows/IO/LoadAssetWindow.h"
    "Source/CADaverUI/Windows/IO/LoadAssetWindow.cpp"
    "Source/CADaverUI/Windows/IO/SaveAssetWindow.h"
    "Source/CADaverUI/Windows/IO/SaveAssetWindow.cpp"
)
source_group("Source/Windows/IO" FILES ${Windows_IO_Files})

set(Windows_Preferences_Files
    "Source/CADaverUI/Windows/Preferences/PreferenceTab.h"
    "Source/CADaverUI/Windows/Preferences/PreferenceTab.cpp"
    "Source/CADaverUI/Windows/Preferences/PreferenceTabFactory.h"
    "Source/CADaverUI/Windows/Preferences/PreferenceTabFactory.cpp"
    "Source/CADaverUI/Windows/Preferences/PreferencesWindow.h"
    "Source/CADaverUI/Windows/Preferences/PreferencesWindow.cpp"
    "Source/CADaverUI/Windows/Preferences/UIPreferencesTab.h"
    "Source/CADaverUI/Windows/Preferences/UIPreferencesTab.cpp"
    "Source/CADaverUI/Windows/Preferences/CameraPreferencesTab.h"
    "Source/CADaverUI/Windows/Preferences/CameraPreferencesTab.cpp"
    "Source/CADaverUI/Windows/Preferences/RenderPreferencesTab.h"
    "Source/CADaverUI/Windows/Preferences/RenderPreferencesTab.cpp"
    "Source/CADaverUI/Windows/Preferences/SVOPreferencesTab.h"
    "Source/CADaverUI/Windows/Preferences/SVOPreferencesTab.cpp"
    "Source/CADaverUI/Windows/Preferences/SdfPreferencesTab.h"
    "Source/CADaverUI/Windows/Preferences/SdfPreferencesTab.cpp"
)
source_group("Source/Windows/Preferences" FILES ${Windows_Preferences_Files})

set(Windows_Asset_Files
    "Source/CADaverUI/Windows/Asset/RigidBodyEditWindow.h"
    "Source/CADaverUI/Windows/Asset/RigidBodyEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/SdfEditWindow.h"
    "Source/CADaverUI/Windows/Asset/SdfEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/SoftBodyEditWindow.h"
    "Source/CADaverUI/Windows/Asset/SoftBodyEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/SplitCurveEditWindow.h"
    "Source/CADaverUI/Windows/Asset/SplitCurveEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/ConstantNumberEditWindow.h"
    "Source/CADaverUI/Windows/Asset/ConstantNumberEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/CurveSdfEditWindow.h"
    "Source/CADaverUI/Windows/Asset/CurveSdfEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/ColorGradientEditWindow.h"
    "Source/CADaverUI/Windows/Asset/ColorGradientEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/ColorTableEditWindow.h"
    "Source/CADaverUI/Windows/Asset/ColorTableEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/GradientEditWindow.h"
    "Source/CADaverUI/Windows/Asset/GradientEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/TextNoteEditWindow.h"
    "Source/CADaverUI/Windows/Asset/TextNoteEditWindow.cpp"
)
source_group("Source/Windows/Asset" FILES ${Windows_Asset_Files})

set(Windows_Asset_Joint_Files
    "Source/CADaverUI/Windows/Asset/Joint/JointBreakEditWindow.h"
    "Source/CADaverUI/Windows/Asset/Joint/JointBreakEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/Joint/JointEditWindow.h"
    "Source/CADaverUI/Windows/Asset/Joint/JointEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/Joint/JointLimitEditWindow.h"
    "Source/CADaverUI/Windows/Asset/Joint/JointLimitEditWindow.cpp"
    "Source/CADaverUI/Windows/Asset/Joint/JointMotorEditWindow.h"
    "Source/CADaverUI/Windows/Asset/Joint/JointMotorEditWindow.cpp"
)
source_group("Source/Windows/Asset/Joint" FILES ${Windows_Asset_Joint_Files})

set(Windows_Script_Files
    "Source/CADaverUI/Windows/Script/ScriptWindow.h"
    "Source/CADaverUI/Windows/Script/ScriptWindow.cpp"
)
source_group("Source/Windows/Script" FILES ${Windows_Script_Files})

set(Windows_Console_Files
    "Source/CADaverUI/Windows/Console/ConsoleStreamBuffer.h"
    "Source/CADaverUI/Windows/Console/ConsoleStreamBuffer.cpp"
    "Source/CADaverUI/Windows/Console/ConsoleWindow.h"
    "Source/CADaverUI/Windows/Console/ConsoleWindow.cpp"
    "Source/CADaverUI/Windows/Console/SystemConsole.h"
    "Source/CADaverUI/Windows/Console/SystemConsole.cpp"
)
source_group("Source/Windows/Console" FILES ${Windows_Console_Files})

set(Windows_Project_Files
    "Source/CADaverUI/Windows/Project/ProgressWindow.h"
    "Source/CADaverUI/Windows/Project/ProgressWindow.cpp"
    "Source/CADaverUI/Windows/Project/TaskNotificationModal.h"
    "Source/CADaverUI/Windows/Project/TaskNotificationModal.cpp"
)
source_group("Source/Windows/Project" FILES ${Windows_Project_Files})

set(UIElement_Files
    "Source/CADaverUI/UIElement/UIElement.h"
    "Source/CADaverUI/UIElement/UIElement.cpp"
    "Source/CADaverUI/UIElement/NullUIElement.h"
    "Source/CADaverUI/UIElement/NullUIElement.cpp"
    "Source/CADaverUI/UIElement/UIElementFactory.h"
    "Source/CADaverUI/UIElement/UIElementFactory.cpp"
)
source_group("Source/UIElement" FILES ${UIElement_Files})

set(UIElement_Menu_Files
    "Source/CADaverUI/UIElement/Menu/MenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/MenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/DynamicMenuNode.h"
    "Source/CADaverUI/UIElement/Menu/DynamicMenuNode.cpp"
    "Source/CADaverUI/UIElement/Menu/DynamicMenuRenderer.h"
    "Source/CADaverUI/UIElement/Menu/DynamicMenuRenderer.cpp"
)
source_group("Source/UIElement/Menu" FILES ${UIElement_Menu_Files})

set(UIElement_Menu_File_Files
    "Source/CADaverUI/UIElement/Menu/File/BaseShapeMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/File/BaseShapeMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/File/LoadAssetMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/File/LoadAssetMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/File/LoadProjectMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/File/LoadProjectMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/File/NewProjectMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/File/NewProjectMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/File/QuitMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/File/QuitMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/File/SaveProjectMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/File/SaveProjectMenuEntry.cpp"
)
source_group("Source/UIElement/Menu/File" FILES ${UIElement_Menu_File_Files})

set(UIElement_Menu_Edit_Files
    "Source/CADaverUI/UIElement/Menu/Edit/UndoMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/Edit/UndoMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/Edit/RedoMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/Edit/RedoMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/Edit/PreferencesMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/Edit/PreferencesMenuEntry.cpp"
)
source_group("Source/UIElement/Menu/Edit" FILES ${UIElement_Menu_Edit_Files})

set(UIElement_Menu_Create_Files
    "Source/CADaverUI/UIElement/Menu/Create/FunctionAssetMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/Create/FunctionAssetMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/Create/LandscapeMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/Create/LandscapeMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/Create/ScreenshotMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/Create/ScreenshotMenuEntry.cpp"
)
source_group("Source/UIElement/Menu/Create" FILES ${UIElement_Menu_Create_Files})

set(UIElement_Menu_Help_Files
    "Source/CADaverUI/UIElement/Menu/Help/AboutMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/Help/AboutMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/Help/CommandsInfoMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/Help/CommandsInfoMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/Help/ConceptsInfoMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/Help/ConceptsInfoMenuEntry.cpp"
    "Source/CADaverUI/UIElement/Menu/Help/WindowsInfoMenuEntry.h"
    "Source/CADaverUI/UIElement/Menu/Help/WindowsInfoMenuEntry.cpp"
)
source_group("Source/UIElement/Menu/Help" FILES ${UIElement_Menu_Help_Files})

set(UIElement_Radio_Files
    "Source/CADaverUI/UIElement/Radio/RadioUIElement.h"
    "Source/CADaverUI/UIElement/Radio/RadioUIElement.cpp"
    "Source/CADaverUI/UIElement/Radio/WireframeRadioElement.h"
    "Source/CADaverUI/UIElement/Radio/WireframeRadioElement.cpp"
    "Source/CADaverUI/UIElement/Radio/CullModeRadioElement.h"
    "Source/CADaverUI/UIElement/Radio/CullModeRadioElement.cpp"
    "Source/CADaverUI/UIElement/Radio/CameraModeRadioElement.h"
    "Source/CADaverUI/UIElement/Radio/CameraModeRadioElement.cpp"
    "Source/CADaverUI/UIElement/Radio/ProjectionRadioElement.h"
    "Source/CADaverUI/UIElement/Radio/ProjectionRadioElement.cpp"
    "Source/CADaverUI/UIElement/Radio/ColorThemeRadioElement.h"
    "Source/CADaverUI/UIElement/Radio/ColorThemeRadioElement.cpp"
)
source_group("Source/UIElement/Radio" FILES ${UIElement_Radio_Files})

set(Search_Files
    "Source/CADaverUI/Search/UIElementSearcher.h"
    "Source/CADaverUI/Search/UIElementSearcher.cpp"
    "Source/CADaverUI/Search/WindowSearcher.h"
    "Source/CADaverUI/Search/WindowSearcher.cpp"
    "Source/CADaverUI/Search/PreferenceTabSearcher.h"
    "Source/CADaverUI/Search/PreferenceTabSearcher.cpp"
    "Source/CADaverUI/Search/SearchBar.h"
    "Source/CADaverUI/Search/SearchBar.cpp"
)
source_group("Source/Search" FILES ${Search_Files})

set(Time_Files
    "Source/CADaverUI/Time/TimeControls.h"
    "Source/CADaverUI/Time/TimeControls.cpp"
)
source_group("Source/Time" FILES ${Time_Files})

set(Commands_Files
    "Source/CADaverUI/Commands/ClickUIElementCommand.h"
    "Source/CADaverUI/Commands/ClickUIElementCommand.cpp"
)
source_group("Source/Commands" FILES ${Commands_Files})

set(Windows_ProjectExplorer_Files
    "Source/CADaverUI/Windows/ProjectExplorer/CardTextFormatter.h"
    "Source/CADaverUI/Windows/ProjectExplorer/CardTextFormatter.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortPillRenderer.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortPillRenderer.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/ProjectWindow.h"
    "Source/CADaverUI/Windows/ProjectExplorer/ProjectWindow.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/SvgIconRenderer.h"
    "Source/CADaverUI/Windows/ProjectExplorer/SvgIconRenderer.cpp"
)
source_group("Source/Windows/ProjectExplorer" FILES ${Windows_ProjectExplorer_Files})

set(Windows_ProjectExplorer_Cards_Files
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/AssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/AssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/AssetCardFactory.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/AssetCardFactory.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/ColorGradientAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/ColorGradientAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/GradientAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/GradientAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/NodeAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/NodeAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/ProgressAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/ProgressAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/SkeletonAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/SkeletonAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/TextNoteAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/TextNoteAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/TextureAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/TextureAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/VectorGraphicsAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/VectorGraphicsAssetCard.cpp"
)
source_group("Source/Windows/ProjectExplorer/Cards" FILES ${Windows_ProjectExplorer_Cards_Files})

set(Windows_ProjectExplorer_Cards_Geometry_Files
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/CadAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/CadAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/CurveSdfAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/CurveSdfAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/SdfAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/SdfAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/SplitCurveAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/SplitCurveAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/TriangulationAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/TriangulationAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/VoxelAsset1BitCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/VoxelAsset1BitCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/VoxelAsset8BitCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Geometry/VoxelAsset8BitCard.cpp"
)
source_group("Source/Windows/ProjectExplorer/Cards/Geometry" FILES ${Windows_ProjectExplorer_Cards_Geometry_Files})

set(Windows_ProjectExplorer_Cards_Joint_Files
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Joint/JointAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Joint/JointAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Joint/JointBreakAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Joint/JointBreakAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Joint/JointLimitAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Joint/JointLimitAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Joint/JointMotorAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Joint/JointMotorAssetCard.cpp"
)
source_group("Source/Windows/ProjectExplorer/Cards/Joint" FILES ${Windows_ProjectExplorer_Cards_Joint_Files})

set(Windows_ProjectExplorer_Cards_Resource_Files
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/AnimationAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/AnimationAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/ColorTableAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/ColorTableAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/FaceValuesAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/FaceValuesAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/RigidBodyAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/RigidBodyAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/SoftBodyAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/SoftBodyAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/TextureResourceAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/TextureResourceAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/TriangulationSkinningAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/TriangulationSkinningAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/UVAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Resource/UVAssetCard.cpp"
)
source_group("Source/Windows/ProjectExplorer/Cards/Resource" FILES ${Windows_ProjectExplorer_Cards_Resource_Files})

set(Windows_ProjectExplorer_Cards_Number_Files
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Number/ConstantNumberAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Number/ConstantNumberAssetCard.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Number/TimeNumberAssetCard.h"
    "Source/CADaverUI/Windows/ProjectExplorer/Cards/Number/TimeNumberAssetCard.cpp"
)
source_group("Source/Windows/ProjectExplorer/Cards/Number" FILES ${Windows_ProjectExplorer_Cards_Number_Files})

set(Windows_ProjectExplorer_PortTag_Files
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/BasePortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/BasePortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/CurvePortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/CurvePortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/DefaultPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/DefaultPortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/FaceValuesPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/FaceValuesPortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/FixedPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/FixedPortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/LinkPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/LinkPortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/OriginPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/OriginPortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/PhysicsPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/PhysicsPortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/PortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/PortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/PortTagFactory.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/PortTagFactory.cpp"
)
source_group("Source/Windows/ProjectExplorer/PortTag" FILES ${Windows_ProjectExplorer_PortTag_Files})

set(Windows_ProjectExplorer_PortTag_Joint_Files
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Joint/JointBreakPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Joint/JointBreakPortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Joint/JointLimitPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Joint/JointLimitPortTag.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Joint/JointMotorPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Joint/JointMotorPortTag.cpp"
)
source_group("Source/Windows/ProjectExplorer/PortTag/Joint" FILES ${Windows_ProjectExplorer_PortTag_Joint_Files})

set(Windows_ProjectExplorer_PortTag_Sdf_Files
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Sdf/SdfPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Sdf/SdfPortTag.cpp"
)
source_group("Source/Windows/ProjectExplorer/PortTag/Sdf" FILES ${Windows_ProjectExplorer_PortTag_Sdf_Files})

set(Windows_ProjectExplorer_PortTag_Number_Files
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Number/NumberPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Number/NumberPortTag.cpp"
)
source_group("Source/Windows/ProjectExplorer/PortTag/Number" FILES ${Windows_ProjectExplorer_PortTag_Number_Files})

set(Windows_ProjectExplorer_PortTag_Gradient_Files
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Gradient/GradientPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Gradient/GradientPortTag.cpp"
)
source_group("Source/Windows/ProjectExplorer/PortTag/Gradient" FILES ${Windows_ProjectExplorer_PortTag_Gradient_Files})

set(Windows_ProjectExplorer_PortTag_Curve_Files
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Curve/CurveLinkPortTag.h"
    "Source/CADaverUI/Windows/ProjectExplorer/PortTag/Curve/CurveLinkPortTag.cpp"
)
source_group("Source/Windows/ProjectExplorer/PortTag/Curve" FILES ${Windows_ProjectExplorer_PortTag_Curve_Files})

set(Windows_ProjectExplorer_SceneGraph_Files
    "Source/CADaverUI/Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
    "Source/CADaverUI/Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"
    "Source/CADaverUI/Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"
    "Source/CADaverUI/Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.cpp"
    "Source/CADaverUI/Windows/ProjectExplorer/SceneGraph/SceneTreeRenderer.h"
    "Source/CADaverUI/Windows/ProjectExplorer/SceneGraph/SceneTreeRenderer.cpp"
)
source_group("Source/Windows/ProjectExplorer/SceneGraph" FILES ${Windows_ProjectExplorer_SceneGraph_Files})

set(ALL_FILES
    ${Source_Files}
    ${Snapshot_Files}
    ${Component_Files}
    ${Windows_Files}
    ${Windows_About_Files}
    ${Windows_Conversion_Cad_Files}
    ${Windows_Conversion_Svo_Files}
    ${Windows_Conversion_Sdf_Files}
    ${Windows_Generator_Files}
    ${Windows_Geometry_Files}
    ${Windows_IO_Files}
    ${Windows_Preferences_Files}
    ${Windows_Asset_Files}
    ${Windows_Asset_Joint_Files}
    ${Windows_Script_Files}
    ${Windows_Console_Files}
    ${Windows_Project_Files}
    ${Windows_ProjectExplorer_Files}
    ${Windows_ProjectExplorer_Cards_Files}
    ${Windows_ProjectExplorer_Cards_Geometry_Files}
    ${Windows_ProjectExplorer_Cards_Joint_Files}
    ${Windows_ProjectExplorer_Cards_Number_Files}
    ${Windows_ProjectExplorer_Cards_Resource_Files}
    ${Windows_ProjectExplorer_PortTag_Files}
    ${Windows_ProjectExplorer_PortTag_Joint_Files}
    ${Windows_ProjectExplorer_PortTag_Sdf_Files}
    ${Windows_ProjectExplorer_PortTag_Number_Files}
    ${Windows_ProjectExplorer_PortTag_Gradient_Files}
    ${Windows_ProjectExplorer_PortTag_Curve_Files}
    ${Windows_ProjectExplorer_SceneGraph_Files}
    ${UIElement_Files}
    ${UIElement_Menu_Files}
    ${UIElement_Menu_File_Files}
    ${UIElement_Menu_Edit_Files}
    ${UIElement_Menu_Create_Files}
    ${UIElement_Menu_Help_Files}
    ${UIElement_Radio_Files}
    ${Search_Files}
    ${Time_Files}
    ${Commands_Files}
)

############################################################################
############################################################################
############################################################################

add_executable(CadaverUITest ${ALL_FILES})
add_library(CadaverUI ${ALL_FILES})
set_property(TARGET CadaverUITest PROPERTY CXX_STANDARD 20)
set_property(TARGET CadaverUI PROPERTY CXX_STANDARD 20)

target_link_libraries(CadaverUITest PRIVATE
    CadaverLibrary
    Catch2::Catch2
    glm::glm
    nlohmann_json::nlohmann_json
    imgui::imgui
    nfd::nfd
)

target_link_libraries(CadaverUI PUBLIC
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

find_package(Polyglot CONFIG REQUIRED)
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
