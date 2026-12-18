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

set(Source_Files
    "Source/CADaverLibrary/testMain.cpp"
)
source_group("Source" FILES ${Source_Files})

set(Conversion_Files
    "Source/CADaverLibrary/Conversion/AssetConverter.h"
    "Source/CADaverLibrary/Conversion/AssetConverter.cpp"
)
source_group("Source/Conversion" FILES ${Conversion_Files})

set(Command_Files
    "Source/CADaverLibrary/Commands/RULES.md"
)
source_group("Source/Commands" FILES ${Command_Files})

set(Command_Conversion_Files
    "Source/CADaverLibrary/Commands/Conversion/ConvertCadToStlCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/ConvertCadToStlCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/ConvertCadToSvoCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/ConvertCadToSvoCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/ConvertClusteringToCadCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/ConvertClusteringToCadCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/ConvertSdfToStlCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/ConvertSdfToStlCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/ConvertSdfToSvoCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/ConvertSdfToSvoCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/ConvertStlToCadCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/ConvertStlToCadCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/ConvertStlToSvoCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/ConvertStlToSvoCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/ConvertSvoToStlCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/ConvertSvoToStlCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/ConvertSvoToStlMarchingCubesCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/ConvertSvoToStlMarchingCubesCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/ConvertSvoToStlSurfaceNetsCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/ConvertSvoToStlSurfaceNetsCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/Voxel/ConvertVoxel1BitTo8BitCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/Voxel/ConvertVoxel1BitTo8BitCommand.cpp"
    "Source/CADaverLibrary/Commands/Conversion/Voxel/ConvertVoxel8BitTo1BitCommand.h"
    "Source/CADaverLibrary/Commands/Conversion/Voxel/ConvertVoxel8BitTo1BitCommand.cpp"
)
source_group("Source/Commands/Conversion" FILES ${Command_Conversion_Files})

set(Command_Generator_Files
    "Source/CADaverLibrary/Commands/Generator/CreateCurveSdfCommand.h"
    "Source/CADaverLibrary/Commands/Generator/CreateCurveSdfCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/GenerateFunctionSdfCommand.h"
    "Source/CADaverLibrary/Commands/Generator/GenerateFunctionSdfCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/GenerateFunctionSvoCommand.h"
    "Source/CADaverLibrary/Commands/Generator/GenerateFunctionSvoCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/GenerateLandscapeCommand.h"
    "Source/CADaverLibrary/Commands/Generator/GenerateLandscapeCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/GetCurveSdfCommand.h"
    "Source/CADaverLibrary/Commands/Generator/GetCurveSdfCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/GetSdfBindingsCommand.h"
    "Source/CADaverLibrary/Commands/Generator/GetSdfBindingsCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/GetSdfDataCommand.h"
    "Source/CADaverLibrary/Commands/Generator/GetSdfDataCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/UpdateCurveSdfCommand.h"
    "Source/CADaverLibrary/Commands/Generator/UpdateCurveSdfCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/UpdateSdfAssetCommand.h"
    "Source/CADaverLibrary/Commands/Generator/UpdateSdfAssetCommand.cpp"
)
source_group("Source/Commands/Generator" FILES ${Command_Generator_Files})

set(Command_Generator_Shape_Basic_Files
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateBoxCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateBoxCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateConeCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateConeCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateCubeCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateCubeCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateCylinderCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateCylinderCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateFrustumCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateFrustumCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GeneratePyramidCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GeneratePyramidCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateSphereCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateSphereCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateTorusCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Basic/GenerateTorusCommand.cpp"
)
source_group("Source/Commands/Generator/Shape/Basic" FILES ${Command_Generator_Shape_Basic_Files})

set(Command_Generator_Shape_Complex_Files
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GenerateCapsuleCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GenerateCapsuleCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GenerateCubeWithHoleCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GenerateCubeWithHoleCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GenerateLBracketCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GenerateLBracketCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GenerateOctahedronCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GenerateOctahedronCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GeneratePlateWithHolesCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GeneratePlateWithHolesCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GeneratePrismCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GeneratePrismCommand.cpp"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GenerateSteppedBlockCommand.h"
    "Source/CADaverLibrary/Commands/Generator/Shape/Complex/GenerateSteppedBlockCommand.cpp"
)
source_group("Source/Commands/Generator/Shape/Complex" FILES ${Command_Generator_Shape_Complex_Files})

set(Command_IO_Files
    "Source/CADaverLibrary/Commands/IO/LoadAssetCommand.h"
    "Source/CADaverLibrary/Commands/IO/LoadAssetCommand.cpp"
    "Source/CADaverLibrary/Commands/IO/LoadProjectCommand.h"
    "Source/CADaverLibrary/Commands/IO/LoadProjectCommand.cpp"
    "Source/CADaverLibrary/Commands/IO/SaveAssetCommand.h"
    "Source/CADaverLibrary/Commands/IO/SaveAssetCommand.cpp"
    "Source/CADaverLibrary/Commands/IO/SaveProjectCommand.h"
    "Source/CADaverLibrary/Commands/IO/SaveProjectCommand.cpp"
)
source_group("Source/Commands/IO" FILES ${Command_IO_Files})

set(IO_Files
    "Source/CADaverLibrary/IO/ProjectArchive.h"
    "Source/CADaverLibrary/IO/ProjectArchive.cpp"
)
source_group("Source/IO" FILES ${IO_Files})

set(IO_AssetLoader_Files
    "Source/CADaverLibrary/IO/AssetLoader/AssetLoader.h"
    "Source/CADaverLibrary/IO/AssetLoader/AssetLoader.cpp"
    "Source/CADaverLibrary/IO/AssetLoader/AssetLoaderFactory.h"
    "Source/CADaverLibrary/IO/AssetLoader/AssetLoaderFactory.cpp"
    "Source/CADaverLibrary/IO/AssetLoader/CadAssetLoader.h"
    "Source/CADaverLibrary/IO/AssetLoader/CadAssetLoader.cpp"
    "Source/CADaverLibrary/IO/AssetLoader/FbxAssetLoader.h"
    "Source/CADaverLibrary/IO/AssetLoader/FbxAssetLoader.cpp"
    "Source/CADaverLibrary/IO/AssetLoader/SdfAssetLoader.h"
    "Source/CADaverLibrary/IO/AssetLoader/SdfAssetLoader.cpp"
    "Source/CADaverLibrary/IO/AssetLoader/TextureAssetLoader.h"
    "Source/CADaverLibrary/IO/AssetLoader/TextureAssetLoader.cpp"
    "Source/CADaverLibrary/IO/AssetLoader/TriangulationAssetLoader.h"
    "Source/CADaverLibrary/IO/AssetLoader/TriangulationAssetLoader.cpp"
    "Source/CADaverLibrary/IO/AssetLoader/VectorGraphicsAssetLoader.h"
    "Source/CADaverLibrary/IO/AssetLoader/VectorGraphicsAssetLoader.cpp"
    "Source/CADaverLibrary/IO/AssetLoader/VoxAssetLoader.h"
    "Source/CADaverLibrary/IO/AssetLoader/VoxAssetLoader.cpp"
    "Source/CADaverLibrary/IO/AssetLoader/VoxelAssetLoader.h"
    "Source/CADaverLibrary/IO/AssetLoader/VoxelAssetLoader.cpp"
)
source_group("Source/IO/AssetLoader" FILES ${IO_AssetLoader_Files})

set(IO_AssetSaver_Files
    "Source/CADaverLibrary/IO/AssetSaver/AssetSaver.h"
    "Source/CADaverLibrary/IO/AssetSaver/AssetSaver.cpp"
    "Source/CADaverLibrary/IO/AssetSaver/AssetSaverFactory.h"
    "Source/CADaverLibrary/IO/AssetSaver/AssetSaverFactory.cpp"
    "Source/CADaverLibrary/IO/AssetSaver/CadAssetSaver.h"
    "Source/CADaverLibrary/IO/AssetSaver/CadAssetSaver.cpp"
    "Source/CADaverLibrary/IO/AssetSaver/SdfAssetSaver.h"
    "Source/CADaverLibrary/IO/AssetSaver/SdfAssetSaver.cpp"
    "Source/CADaverLibrary/IO/AssetSaver/TextureAssetSaver.h"
    "Source/CADaverLibrary/IO/AssetSaver/TextureAssetSaver.cpp"
    "Source/CADaverLibrary/IO/AssetSaver/TriangulationAssetSaver.h"
    "Source/CADaverLibrary/IO/AssetSaver/TriangulationAssetSaver.cpp"
    "Source/CADaverLibrary/IO/AssetSaver/VectorGraphicsAssetSaver.h"
    "Source/CADaverLibrary/IO/AssetSaver/VectorGraphicsAssetSaver.cpp"
    "Source/CADaverLibrary/IO/AssetSaver/VoxAssetSaver.h"
    "Source/CADaverLibrary/IO/AssetSaver/VoxAssetSaver.cpp"
    "Source/CADaverLibrary/IO/AssetSaver/VoxelAssetSaver.h"
    "Source/CADaverLibrary/IO/AssetSaver/VoxelAssetSaver.cpp"
)
source_group("Source/IO/AssetSaver" FILES ${IO_AssetSaver_Files})

set(Command_Project_Files
    "Source/CADaverLibrary/Commands/Project/ClearProjectCommand.h"
    "Source/CADaverLibrary/Commands/Project/ClearProjectCommand.cpp"
    "Source/CADaverLibrary/Commands/Project/DuplicateAssetCommand.h"
    "Source/CADaverLibrary/Commands/Project/DuplicateAssetCommand.cpp"
    "Source/CADaverLibrary/Commands/Project/RemoveAssetCommand.h"
    "Source/CADaverLibrary/Commands/Project/RemoveAssetCommand.cpp"
    "Source/CADaverLibrary/Commands/Project/RenameAssetCommand.h"
    "Source/CADaverLibrary/Commands/Project/RenameAssetCommand.cpp"
    "Source/CADaverLibrary/Commands/Project/GetAssetNamesCommand.h"
    "Source/CADaverLibrary/Commands/Project/GetAssetNamesCommand.cpp"
    "Source/CADaverLibrary/Commands/Project/GetAssetsCommand.h"
    "Source/CADaverLibrary/Commands/Project/GetAssetsCommand.cpp"
    "Source/CADaverLibrary/Commands/Project/GetAssetCountCommand.h"
    "Source/CADaverLibrary/Commands/Project/GetAssetCountCommand.cpp"
    "Source/CADaverLibrary/Commands/Project/GetAssetInfoCommand.h"
    "Source/CADaverLibrary/Commands/Project/GetAssetInfoCommand.cpp"
    "Source/CADaverLibrary/Commands/Project/GetAssetVisibilityCommand.h"
    "Source/CADaverLibrary/Commands/Project/GetAssetVisibilityCommand.cpp"
    "Source/CADaverLibrary/Commands/Project/SetAssetVisibilityCommand.h"
    "Source/CADaverLibrary/Commands/Project/SetAssetVisibilityCommand.cpp"
)
source_group("Source/Commands/Project" FILES ${Command_Project_Files})

set(Command_TextNote_Files
    "Source/CADaverLibrary/Commands/TextNote/CreateTextNoteCommand.h"
    "Source/CADaverLibrary/Commands/TextNote/CreateTextNoteCommand.cpp"
    "Source/CADaverLibrary/Commands/TextNote/GetTextNoteCommand.h"
    "Source/CADaverLibrary/Commands/TextNote/GetTextNoteCommand.cpp"
    "Source/CADaverLibrary/Commands/TextNote/UpdateTextNoteCommand.h"
    "Source/CADaverLibrary/Commands/TextNote/UpdateTextNoteCommand.cpp"
)
source_group("Source/Commands/TextNote" FILES ${Command_TextNote_Files})

set(Command_ColorTable_Files
    "Source/CADaverLibrary/Commands/ColorTable/CreateColorTableCommand.h"
    "Source/CADaverLibrary/Commands/ColorTable/CreateColorTableCommand.cpp"
    "Source/CADaverLibrary/Commands/ColorTable/GetColorTableCommand.h"
    "Source/CADaverLibrary/Commands/ColorTable/GetColorTableCommand.cpp"
    "Source/CADaverLibrary/Commands/ColorTable/UpdateColorTableCommand.h"
    "Source/CADaverLibrary/Commands/ColorTable/UpdateColorTableCommand.cpp"
)
source_group("Source/Commands/ColorTable" FILES ${Command_ColorTable_Files})

set(Command_Gradient_Files
    "Source/CADaverLibrary/Commands/Gradient/CreateGradientCommand.h"
    "Source/CADaverLibrary/Commands/Gradient/CreateGradientCommand.cpp"
    "Source/CADaverLibrary/Commands/Gradient/GetGradientCommand.h"
    "Source/CADaverLibrary/Commands/Gradient/GetGradientCommand.cpp"
    "Source/CADaverLibrary/Commands/Gradient/UpdateGradientCommand.h"
    "Source/CADaverLibrary/Commands/Gradient/UpdateGradientCommand.cpp"
    "Source/CADaverLibrary/Commands/Gradient/CreateColorGradientCommand.h"
    "Source/CADaverLibrary/Commands/Gradient/CreateColorGradientCommand.cpp"
    "Source/CADaverLibrary/Commands/Gradient/GetColorGradientCommand.h"
    "Source/CADaverLibrary/Commands/Gradient/GetColorGradientCommand.cpp"
    "Source/CADaverLibrary/Commands/Gradient/UpdateColorGradientCommand.h"
    "Source/CADaverLibrary/Commands/Gradient/UpdateColorGradientCommand.cpp"
)
source_group("Source/Commands/Gradient" FILES ${Command_Gradient_Files})

set(Command_Number_Files
    "Source/CADaverLibrary/Commands/Number/CreateConstantNumberCommand.h"
    "Source/CADaverLibrary/Commands/Number/CreateConstantNumberCommand.cpp"
    "Source/CADaverLibrary/Commands/Number/GetConstantNumberCommand.h"
    "Source/CADaverLibrary/Commands/Number/GetConstantNumberCommand.cpp"
    "Source/CADaverLibrary/Commands/Number/UpdateConstantNumberCommand.h"
    "Source/CADaverLibrary/Commands/Number/UpdateConstantNumberCommand.cpp"
    "Source/CADaverLibrary/Commands/Number/CreateTimeNumberCommand.h"
    "Source/CADaverLibrary/Commands/Number/CreateTimeNumberCommand.cpp"
)
source_group("Source/Commands/Number" FILES ${Command_Number_Files})

set(Command_Curve_Files
    "Source/CADaverLibrary/Commands/Curve/CreateSplitCurveCommand.h"
    "Source/CADaverLibrary/Commands/Curve/CreateSplitCurveCommand.cpp"
    "Source/CADaverLibrary/Commands/Curve/GetSplitCurveCommand.h"
    "Source/CADaverLibrary/Commands/Curve/GetSplitCurveCommand.cpp"
    "Source/CADaverLibrary/Commands/Curve/UpdateSplitCurveCommand.h"
    "Source/CADaverLibrary/Commands/Curve/UpdateSplitCurveCommand.cpp"
)
source_group("Source/Commands/Curve" FILES ${Command_Curve_Files})

set(Command_Texture_Files
    "Source/CADaverLibrary/Commands/Texture/GetTexturePreviewCommand.h"
    "Source/CADaverLibrary/Commands/Texture/GetTexturePreviewCommand.cpp"
)
source_group("Source/Commands/Texture" FILES ${Command_Texture_Files})

set(Command_Physics_Files
    "Source/CADaverLibrary/Commands/Physics/CreateRigidBodyCommand.h"
    "Source/CADaverLibrary/Commands/Physics/CreateRigidBodyCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/GetRigidBodyCommand.h"
    "Source/CADaverLibrary/Commands/Physics/GetRigidBodyCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/UpdateRigidBodyCommand.h"
    "Source/CADaverLibrary/Commands/Physics/UpdateRigidBodyCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/CreateSoftBodyCommand.h"
    "Source/CADaverLibrary/Commands/Physics/CreateSoftBodyCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/GetSoftBodyCommand.h"
    "Source/CADaverLibrary/Commands/Physics/GetSoftBodyCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/UpdateSoftBodyCommand.h"
    "Source/CADaverLibrary/Commands/Physics/UpdateSoftBodyCommand.cpp"
)
source_group("Source/Commands/Physics" FILES ${Command_Physics_Files})

set(Command_Physics_Joint_Files
    "Source/CADaverLibrary/Commands/Physics/Joint/CreateJointBreakCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/CreateJointBreakCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/Joint/CreateJointCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/CreateJointCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/Joint/CreateJointLimitCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/CreateJointLimitCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/Joint/CreateJointMotorCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/CreateJointMotorCommand.cpp"
)
source_group("Source/Commands/Physics/Joint" FILES ${Command_Physics_Joint_Files})

set(Command_Physics_Joint_Get_Files
    "Source/CADaverLibrary/Commands/Physics/Joint/Get/GetJointBreakCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/Get/GetJointBreakCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/Joint/Get/GetJointCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/Get/GetJointCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/Joint/Get/GetJointLimitCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/Get/GetJointLimitCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/Joint/Get/GetJointMotorCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/Get/GetJointMotorCommand.cpp"
)
source_group("Source/Commands/Physics/Joint/Get" FILES ${Command_Physics_Joint_Get_Files})

set(Command_Physics_Joint_Update_Files
    "Source/CADaverLibrary/Commands/Physics/Joint/Update/UpdateJointBreakCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/Update/UpdateJointBreakCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/Joint/Update/UpdateJointCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/Update/UpdateJointCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/Joint/Update/UpdateJointLimitCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/Update/UpdateJointLimitCommand.cpp"
    "Source/CADaverLibrary/Commands/Physics/Joint/Update/UpdateJointMotorCommand.h"
    "Source/CADaverLibrary/Commands/Physics/Joint/Update/UpdateJointMotorCommand.cpp"
)
source_group("Source/Commands/Physics/Joint/Update" FILES ${Command_Physics_Joint_Update_Files})

set(Command_SceneGraph_Files
    "Source/CADaverLibrary/Commands/SceneGraph/ConnectNodeToPortCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/ConnectNodeToPortCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/ConnectPortsCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/ConnectPortsCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/CreateNodeCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/CreateNodeCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/DisconnectPortsCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/DisconnectPortsCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/UpdateConnectionLocalOffsetCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/UpdateConnectionLocalOffsetCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/UpdateConnectionParametersCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/UpdateConnectionParametersCommand.cpp"
)
source_group("Source/Commands/SceneGraph" FILES ${Command_SceneGraph_Files})

set(Command_SceneGraph_Query_Files
    "Source/CADaverLibrary/Commands/SceneGraph/Query/CanConnectPortsCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/CanConnectPortsCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetNodeConnectionsCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetNodeConnectionsCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetNodePortsCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetNodePortsCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetPortConnectionCountCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetPortConnectionCountCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetPortOwnerCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetPortOwnerCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetSceneGraphCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetSceneGraphCommand.cpp"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetTransformCommand.h"
    "Source/CADaverLibrary/Commands/SceneGraph/Query/GetTransformCommand.cpp"
)
source_group("Source/Commands/SceneGraph/Query" FILES ${Command_SceneGraph_Query_Files})

set(Command_Preferences_Files
    "Source/CADaverLibrary/Commands/Preferences/UpdateCameraPreferencesCommand.h"
    "Source/CADaverLibrary/Commands/Preferences/UpdateCameraPreferencesCommand.cpp"
    "Source/CADaverLibrary/Commands/Preferences/UpdateUIPreferencesCommand.h"
    "Source/CADaverLibrary/Commands/Preferences/UpdateUIPreferencesCommand.cpp"
    "Source/CADaverLibrary/Commands/Preferences/UpdateRenderPreferencesCommand.h"
    "Source/CADaverLibrary/Commands/Preferences/UpdateRenderPreferencesCommand.cpp"
    "Source/CADaverLibrary/Commands/Preferences/UpdateSVOPreferencesCommand.h"
    "Source/CADaverLibrary/Commands/Preferences/UpdateSVOPreferencesCommand.cpp"
    "Source/CADaverLibrary/Commands/Preferences/UpdateSdfPreferencesCommand.h"
    "Source/CADaverLibrary/Commands/Preferences/UpdateSdfPreferencesCommand.cpp"
)
source_group("Source/Commands/Preferences" FILES ${Command_Preferences_Files})

set(Command_Preferences_Query_Files
    "Source/CADaverLibrary/Commands/Preferences/Query/GetCameraPreferencesCommand.h"
    "Source/CADaverLibrary/Commands/Preferences/Query/GetCameraPreferencesCommand.cpp"
    "Source/CADaverLibrary/Commands/Preferences/Query/GetRenderPreferencesCommand.h"
    "Source/CADaverLibrary/Commands/Preferences/Query/GetRenderPreferencesCommand.cpp"
    "Source/CADaverLibrary/Commands/Preferences/Query/GetSVOPreferencesCommand.h"
    "Source/CADaverLibrary/Commands/Preferences/Query/GetSVOPreferencesCommand.cpp"
    "Source/CADaverLibrary/Commands/Preferences/Query/GetSdfPreferencesCommand.h"
    "Source/CADaverLibrary/Commands/Preferences/Query/GetSdfPreferencesCommand.cpp"
    "Source/CADaverLibrary/Commands/Preferences/Query/GetUIPreferencesCommand.h"
    "Source/CADaverLibrary/Commands/Preferences/Query/GetUIPreferencesCommand.cpp"
)
source_group("Source/Commands/Preferences/Query" FILES ${Command_Preferences_Query_Files})

set(Command_Task_Files
    "Source/CADaverLibrary/Commands/Task/GetActiveTasksCommand.h"
    "Source/CADaverLibrary/Commands/Task/GetActiveTasksCommand.cpp"
    "Source/CADaverLibrary/Commands/Task/GetTaskStateCommand.h"
    "Source/CADaverLibrary/Commands/Task/GetTaskStateCommand.cpp"
    "Source/CADaverLibrary/Commands/Task/CancelTaskCommand.h"
    "Source/CADaverLibrary/Commands/Task/CancelTaskCommand.cpp"
)
source_group("Source/Commands/Task" FILES ${Command_Task_Files})

set(Command_Geometry_Files
    "Source/CADaverLibrary/Commands/Geometry/CalculateConnectedComponentsCommand.h"
    "Source/CADaverLibrary/Commands/Geometry/CalculateConnectedComponentsCommand.cpp"
    "Source/CADaverLibrary/Commands/Geometry/ClusterByNormalCommand.h"
    "Source/CADaverLibrary/Commands/Geometry/ClusterByNormalCommand.cpp"
    "Source/CADaverLibrary/Commands/Geometry/CreateCurveAssetCommand.h"
    "Source/CADaverLibrary/Commands/Geometry/CreateCurveAssetCommand.cpp"
    "Source/CADaverLibrary/Commands/Geometry/ExtrudeCadFacesCommand.h"
    "Source/CADaverLibrary/Commands/Geometry/ExtrudeCadFacesCommand.cpp"
    "Source/CADaverLibrary/Commands/Geometry/GetCurveAssetCommand.h"
    "Source/CADaverLibrary/Commands/Geometry/GetCurveAssetCommand.cpp"
    "Source/CADaverLibrary/Commands/Geometry/UpdateCurvePointsCommand.h"
    "Source/CADaverLibrary/Commands/Geometry/UpdateCurvePointsCommand.cpp"
    "Source/CADaverLibrary/Commands/Geometry/SimplifyMeshCommand.h"
    "Source/CADaverLibrary/Commands/Geometry/SimplifyMeshCommand.cpp"
    "Source/CADaverLibrary/Commands/Geometry/SplitClustersToAssetsCommand.h"
    "Source/CADaverLibrary/Commands/Geometry/SplitClustersToAssetsCommand.cpp"
    "Source/CADaverLibrary/Commands/Geometry/GetAssetAABBCommand.h"
    "Source/CADaverLibrary/Commands/Geometry/GetAssetAABBCommand.cpp"
    "Source/CADaverLibrary/Commands/Geometry/GetProjectAABBCommand.h"
    "Source/CADaverLibrary/Commands/Geometry/GetProjectAABBCommand.cpp"
)
source_group("Source/Commands/Geometry" FILES ${Command_Geometry_Files})

set(Command_Selection_Files
    "Source/CADaverLibrary/Commands/Selection/ClearSelectionCommand.h"
    "Source/CADaverLibrary/Commands/Selection/ClearSelectionCommand.cpp"
    "Source/CADaverLibrary/Commands/Selection/GetAssetSelectionCommand.h"
    "Source/CADaverLibrary/Commands/Selection/GetAssetSelectionCommand.cpp"
    "Source/CADaverLibrary/Commands/Selection/GetSelectedAssetsCommand.h"
    "Source/CADaverLibrary/Commands/Selection/GetSelectedAssetsCommand.cpp"
    "Source/CADaverLibrary/Commands/Selection/PickAssetCommand.h"
    "Source/CADaverLibrary/Commands/Selection/PickAssetCommand.cpp"
    "Source/CADaverLibrary/Commands/Selection/SelectAssetCommand.h"
    "Source/CADaverLibrary/Commands/Selection/SelectAssetCommand.cpp"
    "Source/CADaverLibrary/Commands/Selection/SelectByRectCommand.h"
    "Source/CADaverLibrary/Commands/Selection/SelectByRectCommand.cpp"
)
source_group("Source/Commands/Selection" FILES ${Command_Selection_Files})

set(Picking_Files
    "Source/CADaverLibrary/Picking/AssetPicker.h"
    "Source/CADaverLibrary/Picking/AssetPicker.cpp"
    "Source/CADaverLibrary/Picking/FrustumContainment.h"
    "Source/CADaverLibrary/Picking/PickResult.h"
    "Source/CADaverLibrary/Picking/PickResult.cpp"
    "Source/CADaverLibrary/Picking/RectSelectionContainment.h"
    "Source/CADaverLibrary/Picking/RectSelectionVisibility.h"
    "Source/CADaverLibrary/Picking/SelectionFrustum.h"
    "Source/CADaverLibrary/Picking/SelectionFrustum.cpp"
    "Source/CADaverLibrary/Picking/SelectionVisibilityBuffer.h"
    "Source/CADaverLibrary/Picking/SelectionVisibilityBuffer.cpp"
)
source_group("Source/Picking" FILES ${Picking_Files})

set(Picking_AssetRayPicker_Files
    "Source/CADaverLibrary/Picking/AssetRayPicker/AssetRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/AssetRayPicker.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/AssetRayPickerFactory.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/AssetRayPickerFactory.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/CadAssetRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/CadAssetRayPicker.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/CurveAssetRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/CurveAssetRayPicker.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/Joint/JointAssetRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/Joint/JointAssetRayPicker.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/Node/NodeAssetRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/Node/NodeAssetRayPicker.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/SdfAssetRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/SdfAssetRayPicker.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/TextureAssetRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/TextureAssetRayPicker.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/VectorGraphicsAssetRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/VectorGraphicsAssetRayPicker.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/TriangulationAssetRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/TriangulationAssetRayPicker.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/TriangulationRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/TriangulationRayPicker.cpp"
    "Source/CADaverLibrary/Picking/AssetRayPicker/VoxelAssetRayPicker.h"
    "Source/CADaverLibrary/Picking/AssetRayPicker/VoxelAssetRayPicker.cpp"
)
source_group("Source/Picking/AssetRayPicker" FILES ${Picking_AssetRayPicker_Files})

set(Database_Preferences_Files
    "Source/CADaverLibrary/Database/Preferences/Preferences.h"
    "Source/CADaverLibrary/Database/Preferences/Preferences.cpp"
    "Source/CADaverLibrary/Database/Preferences/UIPreferences.h"
    "Source/CADaverLibrary/Database/Preferences/UIPreferences.cpp"
    "Source/CADaverLibrary/Database/Preferences/CameraPreferences.h"
    "Source/CADaverLibrary/Database/Preferences/CameraPreferences.cpp"
    "Source/CADaverLibrary/Database/Preferences/RenderPreferences.h"
    "Source/CADaverLibrary/Database/Preferences/RenderPreferences.cpp"
    "Source/CADaverLibrary/Database/Preferences/SVOPreferences.h"
    "Source/CADaverLibrary/Database/Preferences/SVOPreferences.cpp"
    "Source/CADaverLibrary/Database/Preferences/SdfPreferences.h"
    "Source/CADaverLibrary/Database/Preferences/SdfPreferences.cpp"
)
source_group("Source/Database/Preferences" FILES ${Database_Preferences_Files})

set(Command_Time_Files
    "Source/CADaverLibrary/Commands/Time/GetCurrentTimeCommand.h"
    "Source/CADaverLibrary/Commands/Time/GetCurrentTimeCommand.cpp"
    "Source/CADaverLibrary/Commands/Time/StepTimeCommand.h"
    "Source/CADaverLibrary/Commands/Time/StepTimeCommand.cpp"
)
source_group("Source/Commands/Time" FILES ${Command_Time_Files})

set(Database_Files
    "Source/CADaverLibrary/Database/Database.h"
    "Source/CADaverLibrary/Database/Database.cpp"
    "Source/CADaverLibrary/Database/Project.h"
    "Source/CADaverLibrary/Database/Project.cpp"
    "Source/CADaverLibrary/Database/Asset.h"
    "Source/CADaverLibrary/Database/Asset.cpp"
    "Source/CADaverLibrary/Database/Physics/PhysicsSimulation.h"
    "Source/CADaverLibrary/Database/Physics/PhysicsSimulation.cpp"
)
source_group("Source/Database" FILES ${Database_Files})

set(Database_Port_Files
    "Source/CADaverLibrary/Database/Port/CadaverPorts.h"
    "Source/CADaverLibrary/Database/Port/CadaverPorts.cpp"
)
source_group("Source/Database/Port" FILES ${Database_Port_Files})

set(Database_Port_Joint_Files
    "Source/CADaverLibrary/Database/Port/Joint/JointBreakSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Joint/JointBreakSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Joint/JointBreakTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Joint/JointBreakTargetPort.cpp"
    "Source/CADaverLibrary/Database/Port/Joint/JointLimitSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Joint/JointLimitSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Joint/JointLimitTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Joint/JointLimitTargetPort.cpp"
    "Source/CADaverLibrary/Database/Port/Joint/JointMotorSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Joint/JointMotorSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Joint/JointMotorTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Joint/JointMotorTargetPort.cpp"
    "Source/CADaverLibrary/Database/Port/CurvePort.h"
    "Source/CADaverLibrary/Database/Port/CurvePort.cpp"
    "Source/CADaverLibrary/Database/Port/Joint/SingleBasePort.h"
    "Source/CADaverLibrary/Database/Port/Joint/SingleBasePort.cpp"
)
source_group("Source/Database/Port/Joint" FILES ${Database_Port_Joint_Files})

set(Database_Port_Source_Files
    "Source/CADaverLibrary/Database/Port/Source/AnimationSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Source/AnimationSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Source/ColorTableSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Source/ColorTableSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Source/FaceValuesSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Source/FaceValuesSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Source/PhysicsSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Source/PhysicsSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Source/SkeletonSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Source/SkeletonSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Source/SkinningSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Source/SkinningSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Source/TextSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Source/TextSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Source/TextureSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Source/TextureSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Source/UVSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Source/UVSourcePort.cpp"
)
source_group("Source/Database/Port/Source" FILES ${Database_Port_Source_Files})

set(Database_Port_Target_Files
    "Source/CADaverLibrary/Database/Port/Target/AnimationTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Target/AnimationTargetPort.cpp"
    "Source/CADaverLibrary/Database/Port/Target/ColorTableTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Target/ColorTableTargetPort.cpp"
    "Source/CADaverLibrary/Database/Port/Target/FaceValuesTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Target/FaceValuesTargetPort.cpp"
    "Source/CADaverLibrary/Database/Port/Target/PhysicsTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Target/PhysicsTargetPort.cpp"
    "Source/CADaverLibrary/Database/Port/Target/SkeletonTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Target/SkeletonTargetPort.cpp"
    "Source/CADaverLibrary/Database/Port/Target/SkinningTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Target/SkinningTargetPort.cpp"
    "Source/CADaverLibrary/Database/Port/Target/TextureTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Target/TextureTargetPort.cpp"
    "Source/CADaverLibrary/Database/Port/Target/UVTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Target/UVTargetPort.cpp"
)
source_group("Source/Database/Port/Target" FILES ${Database_Port_Target_Files})

set(Database_Port_Gradient_Files
    "Source/CADaverLibrary/Database/Port/Gradient/ColorGradientSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Gradient/ColorGradientSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Gradient/GradientSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Gradient/GradientSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Gradient/GradientTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Gradient/GradientTargetPort.cpp"
)
source_group("Source/Database/Port/Gradient" FILES ${Database_Port_Gradient_Files})

set(Database_Port_Number_Files
    "Source/CADaverLibrary/Database/Port/Number/NumberSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Number/NumberSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Number/NumberTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Number/NumberTargetPort.cpp"
)
source_group("Source/Database/Port/Number" FILES ${Database_Port_Number_Files})

set(Database_Port_Curve_Files
    "Source/CADaverLibrary/Database/Port/Curve/CurveSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Curve/CurveSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Curve/CurveTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Curve/CurveTargetPort.cpp"
)
source_group("Source/Database/Port/Curve" FILES ${Database_Port_Curve_Files})

set(Database_Port_Sdf_Files
    "Source/CADaverLibrary/Database/Port/Sdf/SdfSourcePort.h"
    "Source/CADaverLibrary/Database/Port/Sdf/SdfSourcePort.cpp"
    "Source/CADaverLibrary/Database/Port/Sdf/SdfTargetPort.h"
    "Source/CADaverLibrary/Database/Port/Sdf/SdfTargetPort.cpp"
)
source_group("Source/Database/Port/Sdf" FILES ${Database_Port_Sdf_Files})

set(Database_Selection_Files
    "Source/CADaverLibrary/Database/Selection/AnyTrueMergeStrategy.h"
    "Source/CADaverLibrary/Database/Selection/AnyTrueMergeStrategy.cpp"
    "Source/CADaverLibrary/Database/Selection/CadFaceSubObjectSelection.h"
    "Source/CADaverLibrary/Database/Selection/CadFaceSubObjectSelection.cpp"
    "Source/CADaverLibrary/Database/Selection/Selection.h"
    "Source/CADaverLibrary/Database/Selection/Selection.cpp"
    "Source/CADaverLibrary/Database/Selection/SelectionEntry.h"
    "Source/CADaverLibrary/Database/Selection/SelectionEntry.cpp"
    "Source/CADaverLibrary/Database/Selection/SubObjectSelection.h"
    "Source/CADaverLibrary/Database/Selection/SubObjectSelection.cpp"
    "Source/CADaverLibrary/Database/Selection/SubObjectSelectionFactory.h"
    "Source/CADaverLibrary/Database/Selection/SubObjectSelectionFactory.cpp"
    "Source/CADaverLibrary/Database/Selection/TriangleSubObjectSelection.h"
    "Source/CADaverLibrary/Database/Selection/TriangleSubObjectSelection.cpp"
    "Source/CADaverLibrary/Database/Selection/VoxelSubObjectSelection.h"
    "Source/CADaverLibrary/Database/Selection/VoxelSubObjectSelection.cpp"
)
source_group("Source/Database/Selection" FILES ${Database_Selection_Files})

set(Execution_Files
    "Source/CADaverLibrary/Execution/Command.h"
    "Source/CADaverLibrary/Execution/Command.cpp"
    "Source/CADaverLibrary/Execution/CommandFactory.h"
    "Source/CADaverLibrary/Execution/CommandFactory.cpp"
    "Source/CADaverLibrary/Execution/Defer.h"
    "Source/CADaverLibrary/Execution/Defer.cpp"
    "Source/CADaverLibrary/Execution/ErrorResult.h"
    "Source/CADaverLibrary/Execution/ErrorResult.cpp"
    "Source/CADaverLibrary/Execution/GatedDatabase.h"
    "Source/CADaverLibrary/Execution/GatedDatabase.cpp"
    "Source/CADaverLibrary/Execution/ScriptBridge.h"
    "Source/CADaverLibrary/Execution/ScriptBridge.cpp"
    "Source/CADaverLibrary/Execution/UndoContainer.h"
    "Source/CADaverLibrary/Execution/UndoContainer.cpp"
    "Source/CADaverLibrary/Execution/UndoStack.h"
    "Source/CADaverLibrary/Execution/UndoStack.cpp"
)
source_group("Source/Execution" FILES ${Execution_Files})

set(Utility_Files
    "Source/CADaverLibrary/Utility/IOValueGrabber.h"
    "Source/CADaverLibrary/Utility/IOValueGrabber.cpp"
    "Source/CADaverLibrary/Utility/LuaSVOField.h"
    "Source/CADaverLibrary/Utility/LuaSVOField.cpp"
    "Source/CADaverLibrary/Utility/MatrixJson.h"
    "Source/CADaverLibrary/Utility/MatrixJson.cpp"
)
source_group("Source/Utility" FILES ${Utility_Files})

set(Mcp_Files
    "Source/CADaverLibrary/MCP/McpPipeStream.h"
    "Source/CADaverLibrary/MCP/McpPipeStream.cpp"
    "Source/CADaverLibrary/MCP/McpServer.h"
    "Source/CADaverLibrary/MCP/McpServer.cpp"
    "Source/CADaverLibrary/MCP/McpSocketServer.h"
    "Source/CADaverLibrary/MCP/McpSocketServer.cpp"
)
source_group("Source/MCP" FILES ${Mcp_Files})

set(Command_Search_Files
    "Source/CADaverLibrary/Commands/Search/GetDocumentationCommand.h"
    "Source/CADaverLibrary/Commands/Search/GetDocumentationCommand.cpp"
    "Source/CADaverLibrary/Commands/Search/SearchCommand.h"
    "Source/CADaverLibrary/Commands/Search/SearchCommand.cpp"
)
source_group("Source/Commands/Search" FILES ${Command_Search_Files})

set(Concept_Files
    "Source/CADaverLibrary/Concept/Concept.h"
    "Source/CADaverLibrary/Concept/Concept.cpp"
    "Source/CADaverLibrary/Concept/ConceptFactory.h"
    "Source/CADaverLibrary/Concept/ConceptFactory.cpp"
    "Source/CADaverLibrary/Concept/AssetConcept.h"
    "Source/CADaverLibrary/Concept/AssetConcept.cpp"
    "Source/CADaverLibrary/Concept/CommandConcept.h"
    "Source/CADaverLibrary/Concept/CommandConcept.cpp"
    "Source/CADaverLibrary/Concept/CommandLineConcept.h"
    "Source/CADaverLibrary/Concept/CommandLineConcept.cpp"
    "Source/CADaverLibrary/Concept/McpConcept.h"
    "Source/CADaverLibrary/Concept/McpConcept.cpp"
    "Source/CADaverLibrary/Concept/StepFileConcept.h"
    "Source/CADaverLibrary/Concept/StepFileConcept.cpp"
    "Source/CADaverLibrary/Concept/StlFileConcept.h"
    "Source/CADaverLibrary/Concept/StlFileConcept.cpp"
    "Source/CADaverLibrary/Concept/SubAssetConcept.h"
    "Source/CADaverLibrary/Concept/SubAssetConcept.cpp"
    "Source/CADaverLibrary/Concept/SvoFileConcept.h"
    "Source/CADaverLibrary/Concept/SvoFileConcept.cpp"
)
source_group("Source/Concept" FILES ${Concept_Files})

set(Search_Files
    "Source/CADaverLibrary/Search/AssetSearcher.h"
    "Source/CADaverLibrary/Search/AssetSearcher.cpp"
    "Source/CADaverLibrary/Search/CommandSearcher.h"
    "Source/CADaverLibrary/Search/CommandSearcher.cpp"
    "Source/CADaverLibrary/Search/ConceptSearcher.h"
    "Source/CADaverLibrary/Search/ConceptSearcher.cpp"
    "Source/CADaverLibrary/Search/SearchMatcher.h"
    "Source/CADaverLibrary/Search/SearchMatcher.cpp"
    "Source/CADaverLibrary/Search/SearchResult.h"
    "Source/CADaverLibrary/Search/SearchResult.cpp"
    "Source/CADaverLibrary/Search/SearchService.h"
    "Source/CADaverLibrary/Search/SearchService.cpp"
    "Source/CADaverLibrary/Search/Searcher.h"
    "Source/CADaverLibrary/Search/Searcher.cpp"
)
source_group("Source/Search" FILES ${Search_Files})

set(Database_Asset_Files
    "Source/CADaverLibrary/Database/Asset/CadaverAssetFactory.h"
    "Source/CADaverLibrary/Database/Asset/CadaverAssetFactory.cpp"
    "Source/CADaverLibrary/Database/Asset/ColorGradientAsset.h"
    "Source/CADaverLibrary/Database/Asset/ColorGradientAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/GradientAsset.h"
    "Source/CADaverLibrary/Database/Asset/GradientAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/ProgressBarAsset.h"
    "Source/CADaverLibrary/Database/Asset/ProgressBarAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/NodeAsset.h"
    "Source/CADaverLibrary/Database/Asset/NodeAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/SkeletonAsset.h"
    "Source/CADaverLibrary/Database/Asset/SkeletonAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/TextNoteAsset.h"
    "Source/CADaverLibrary/Database/Asset/TextNoteAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/TextureAsset.h"
    "Source/CADaverLibrary/Database/Asset/TextureAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/VectorGraphicsAsset.h"
    "Source/CADaverLibrary/Database/Asset/VectorGraphicsAsset.cpp"
)
source_group("Source/Database/Asset" FILES ${Database_Asset_Files})

set(Database_Asset_Number_Files
    "Source/CADaverLibrary/Database/Asset/Number/ConstantNumberAsset.h"
    "Source/CADaverLibrary/Database/Asset/Number/ConstantNumberAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/Number/TimeNumberAsset.h"
    "Source/CADaverLibrary/Database/Asset/Number/TimeNumberAsset.cpp"
)
source_group("Source/Database/Asset/Number" FILES ${Database_Asset_Number_Files})

set(Database_Asset_Geometry_Files
    "Source/CADaverLibrary/Database/Asset/Geometry/CadAsset.h"
    "Source/CADaverLibrary/Database/Asset/Geometry/CadAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/Geometry/CurveAsset.h"
    "Source/CADaverLibrary/Database/Asset/Geometry/CurveAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/Geometry/CurveSdfAsset.h"
    "Source/CADaverLibrary/Database/Asset/Geometry/CurveSdfAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/Geometry/CurveKind.h"
    "Source/CADaverLibrary/Database/Asset/Geometry/SdfAsset.h"
    "Source/CADaverLibrary/Database/Asset/Geometry/SdfAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/Geometry/SplitCurveAsset.h"
    "Source/CADaverLibrary/Database/Asset/Geometry/SplitCurveAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/Geometry/TriangulationAsset.h"
    "Source/CADaverLibrary/Database/Asset/Geometry/TriangulationAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/Geometry/VoxelAsset1Bit.h"
    "Source/CADaverLibrary/Database/Asset/Geometry/VoxelAsset1Bit.cpp"
    "Source/CADaverLibrary/Database/Asset/Geometry/VoxelAsset8Bit.h"
    "Source/CADaverLibrary/Database/Asset/Geometry/VoxelAsset8Bit.cpp"
)
source_group("Source/Database/Asset/Geometry" FILES ${Database_Asset_Geometry_Files})

set(Database_Asset_Resource_Files
    "Source/CADaverLibrary/Database/Asset/Resource/AnimationResource.h"
    "Source/CADaverLibrary/Database/Asset/Resource/AnimationResource.cpp"
    "Source/CADaverLibrary/Database/Asset/Resource/ColorTableResource.h"
    "Source/CADaverLibrary/Database/Asset/Resource/ColorTableResource.cpp"
    "Source/CADaverLibrary/Database/Asset/Resource/FaceValuesResource.h"
    "Source/CADaverLibrary/Database/Asset/Resource/FaceValuesResource.cpp"
    "Source/CADaverLibrary/Database/Asset/Resource/RigidBodyResource.h"
    "Source/CADaverLibrary/Database/Asset/Resource/RigidBodyResource.cpp"
    "Source/CADaverLibrary/Database/Asset/Resource/SoftBodyResource.h"
    "Source/CADaverLibrary/Database/Asset/Resource/SoftBodyResource.cpp"
    "Source/CADaverLibrary/Database/Asset/Resource/TextureResource.h"
    "Source/CADaverLibrary/Database/Asset/Resource/TextureResource.cpp"
    "Source/CADaverLibrary/Database/Asset/Resource/TriangulationSkinningResource.h"
    "Source/CADaverLibrary/Database/Asset/Resource/TriangulationSkinningResource.cpp"
    "Source/CADaverLibrary/Database/Asset/Resource/UVResource.h"
    "Source/CADaverLibrary/Database/Asset/Resource/UVResource.cpp"
)
source_group("Source/Database/Asset/Resource" FILES ${Database_Asset_Resource_Files})

set(Database_Asset_Joint_Files
    "Source/CADaverLibrary/Database/Asset/Joint/JointAsset.h"
    "Source/CADaverLibrary/Database/Asset/Joint/JointAsset.cpp"
    "Source/CADaverLibrary/Database/Asset/Joint/JointBreakResource.h"
    "Source/CADaverLibrary/Database/Asset/Joint/JointBreakResource.cpp"
    "Source/CADaverLibrary/Database/Asset/Joint/JointLimitResource.h"
    "Source/CADaverLibrary/Database/Asset/Joint/JointLimitResource.cpp"
    "Source/CADaverLibrary/Database/Asset/Joint/JointMotorResource.h"
    "Source/CADaverLibrary/Database/Asset/Joint/JointMotorResource.cpp"
)
source_group("Source/Database/Asset/Joint" FILES ${Database_Asset_Joint_Files})

set(Snapshot_Files
    "Source/CADaverLibrary/Snapshot/AssetDetailQuery.h"
    "Source/CADaverLibrary/Snapshot/AssetDetailQuery.cpp"
    "Source/CADaverLibrary/Snapshot/AssetSnapshot.h"
    "Source/CADaverLibrary/Snapshot/AssetSnapshot.cpp"
    "Source/CADaverLibrary/Snapshot/ConnectionSnapshot.h"
    "Source/CADaverLibrary/Snapshot/ConnectionSnapshot.cpp"
    "Source/CADaverLibrary/Snapshot/PortSnapshot.h"
    "Source/CADaverLibrary/Snapshot/PortSnapshot.cpp"
    "Source/CADaverLibrary/Snapshot/ProjectSnapshot.h"
    "Source/CADaverLibrary/Snapshot/ProjectSnapshot.cpp"
)
source_group("Source/Snapshot" FILES ${Snapshot_Files})

set(Snapshot_Details_Files
    "Source/CADaverLibrary/Snapshot/Details/AssetDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/AssetDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/AssetDetailsFactory.h"
    "Source/CADaverLibrary/Snapshot/Details/AssetDetailsFactory.cpp"
    "Source/CADaverLibrary/Snapshot/Details/TexturePreviewHelper.h"
    "Source/CADaverLibrary/Snapshot/Details/TexturePreviewHelper.cpp"
)
source_group("Source/Snapshot/Details" FILES ${Snapshot_Details_Files})

set(Snapshot_Details_General_Files
    "Source/CADaverLibrary/Snapshot/Details/General/ColorGradientDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/General/ColorGradientDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/General/ConstantNumberDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/General/ConstantNumberDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/General/GradientDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/General/GradientDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/General/SkeletonDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/General/SkeletonDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/General/TextNoteDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/General/TextNoteDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/General/TextureDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/General/TextureDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/General/VectorGraphicsDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/General/VectorGraphicsDetailsCollector.cpp"
)
source_group("Source/Snapshot/Details/General" FILES ${Snapshot_Details_General_Files})

set(Snapshot_Details_Geometry_Files
    "Source/CADaverLibrary/Snapshot/Details/Geometry/CadDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/CadDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/CurveDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/CurveDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/CurveSdfDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/CurveSdfDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/SdfDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/SdfDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/SplitCurveDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/SplitCurveDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/TriangulationDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/TriangulationDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/Voxel1BitDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/Voxel1BitDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/Voxel8BitDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Geometry/Voxel8BitDetailsCollector.cpp"
)
source_group("Source/Snapshot/Details/Geometry" FILES ${Snapshot_Details_Geometry_Files})

set(Snapshot_Details_Joint_Files
    "Source/CADaverLibrary/Snapshot/Details/Joint/JointBreakDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Joint/JointBreakDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Joint/JointDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Joint/JointDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Joint/JointLimitDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Joint/JointLimitDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Joint/JointMotorDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Joint/JointMotorDetailsCollector.cpp"
)
source_group("Source/Snapshot/Details/Joint" FILES ${Snapshot_Details_Joint_Files})

set(Snapshot_Details_Resource_Files
    "Source/CADaverLibrary/Snapshot/Details/Resource/AnimationDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Resource/AnimationDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Resource/ColorTableDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Resource/ColorTableDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Resource/FaceValuesDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Resource/FaceValuesDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Resource/RigidBodyDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Resource/RigidBodyDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Resource/SoftBodyDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Resource/SoftBodyDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Resource/TextureResourceDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Resource/TextureResourceDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Resource/TriangulationSkinningDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Resource/TriangulationSkinningDetailsCollector.cpp"
    "Source/CADaverLibrary/Snapshot/Details/Resource/UVDetailsCollector.h"
    "Source/CADaverLibrary/Snapshot/Details/Resource/UVDetailsCollector.cpp"
)
source_group("Source/Snapshot/Details/Resource" FILES ${Snapshot_Details_Resource_Files})

set(Command_Project_Snapshot_Files
    "Source/CADaverLibrary/Commands/Project/Snapshot/GetProjectSnapshotCommand.h"
    "Source/CADaverLibrary/Commands/Project/Snapshot/GetProjectSnapshotCommand.cpp"
)
source_group("Source/Commands/Project/Snapshot" FILES ${Command_Project_Snapshot_Files})

set(ALL_FILES
    ${Source_Files}
    ${Snapshot_Files}
    ${Snapshot_Details_Files}
    ${Snapshot_Details_General_Files}
    ${Snapshot_Details_Geometry_Files}
    ${Snapshot_Details_Joint_Files}
    ${Snapshot_Details_Resource_Files}
    ${Command_Project_Snapshot_Files}
    ${Conversion_Files}
    ${Command_Files}
    ${Command_Conversion_Files}
    ${Command_Generator_Files}
    ${Command_Generator_Shape_Basic_Files}
    ${Command_Generator_Shape_Complex_Files}
    ${Command_IO_Files}
    ${IO_Files}
    ${IO_AssetLoader_Files}
    ${IO_AssetSaver_Files}
    ${Command_Project_Files}
    ${Command_TextNote_Files}
    ${Command_ColorTable_Files}
    ${Command_Gradient_Files}
    ${Command_Number_Files}
    ${Command_Curve_Files}
    ${Command_Texture_Files}
    ${Command_Physics_Files}
    ${Command_Physics_Joint_Files}
    ${Command_Physics_Joint_Get_Files}
    ${Command_Physics_Joint_Update_Files}
    ${Command_SceneGraph_Files}
    ${Command_SceneGraph_Query_Files}
    ${Command_Preferences_Files}
    ${Command_Preferences_Query_Files}
    ${Command_Task_Files}
    ${Command_Geometry_Files}
    ${Command_Time_Files}
    ${Command_Selection_Files}
    ${Picking_Files}
    ${Picking_AssetRayPicker_Files}
    ${Command_Search_Files}
    ${Concept_Files}
    ${Search_Files}
    ${Database_Preferences_Files}
    ${Database_Files}
    ${Database_Port_Files}
    ${Database_Port_Joint_Files}
    ${Database_Port_Source_Files}
    ${Database_Port_Target_Files}
    ${Database_Port_Gradient_Files}
    ${Database_Port_Number_Files}
    ${Database_Port_Curve_Files}
    ${Database_Port_Sdf_Files}
    ${Database_Selection_Files}
    ${Database_Asset_Files}
    ${Database_Asset_Number_Files}
    ${Database_Asset_Geometry_Files}
    ${Database_Asset_Joint_Files}
    ${Database_Asset_Resource_Files}
    ${Execution_Files}
    ${Utility_Files}
    ${Mcp_Files}
)

############################################################################
############################################################################
############################################################################

add_executable(CadaverLibraryTest ${ALL_FILES})
add_library(CadaverLibrary ${ALL_FILES})
set_property(TARGET CadaverLibraryTest PROPERTY CXX_STANDARD 20)
set_property(TARGET CadaverLibrary PROPERTY CXX_STANDARD 20)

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
