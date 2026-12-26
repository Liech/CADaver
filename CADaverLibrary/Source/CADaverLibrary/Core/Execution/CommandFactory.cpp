#include "Core/Execution/CommandFactory.h"

#include "Resources/ColorTable/CreateColorTableCommand.h"
#include "Resources/ColorTable/GetColorTableCommand.h"
#include "Resources/ColorTable/UpdateColorTableCommand.h"
#include "Resources/Material/CreateMaterialCommand.h"
#include "Resources/Material/GetMaterialCommand.h"
#include "Resources/Material/UpdateMaterialCommand.h"
#include "Physics/CollisionShape/CreateCollisionShapeCommand.h"
#include "Physics/CollisionShape/GetCollisionShapeCommand.h"
#include "Physics/CollisionShape/UpdateCollisionShapeCommand.h"
#include "Region/CreateBoxRegionCommand.h"
#include "Region/GetBoxRegionCommand.h"
#include "Region/UpdateBoxRegionCommand.h"
#include "Geometry/Conversion/Commands/ConvertCadToStlCommand.h"
#include "Geometry/Conversion/Commands/ConvertCadToSvoCommand.h"
#include "Geometry/Conversion/Commands/ConvertClusteringToCadCommand.h"
#include "Geometry/Conversion/Commands/ConvertSdfToStlCommand.h"
#include "Geometry/Conversion/Commands/ConvertSdfToSvoCommand.h"
#include "Geometry/Conversion/Commands/ConvertStlToCadCommand.h"
#include "Geometry/Conversion/Commands/ConvertStlToSvoCommand.h"
#include "Geometry/Conversion/Commands/ConvertSvoToStlCommand.h"
#include "Geometry/Conversion/Commands/ConvertSvoToStlMarchingCubesCommand.h"
#include "Geometry/Conversion/Commands/ConvertSvoToStlSurfaceNetsCommand.h"
#include "Geometry/Conversion/Commands/Voxel/ConvertVoxel1BitTo8BitCommand.h"
#include "Geometry/Conversion/Commands/Voxel/ConvertVoxel8BitTo1BitCommand.h"
#include "Geometry/Curve/Commands/CreateSplitCurveCommand.h"
#include "Geometry/Curve/Commands/GetSplitCurveCommand.h"
#include "Geometry/Curve/Commands/UpdateSplitCurveCommand.h"
#include "Geometry/Sdf/Commands/CreateCurveSdfCommand.h"
#include "Geometry/Generator/GenerateFunctionSdfCommand.h"
#include "Geometry/Generator/GenerateFunctionSvoCommand.h"
#include "Geometry/Generator/GenerateLandscapeCommand.h"
#include "Geometry/Sdf/Commands/GetCurveSdfCommand.h"
#include "Geometry/Sdf/Commands/GetSdfBindingsCommand.h"
#include "Geometry/Sdf/Commands/GetSdfDataCommand.h"
#include "Geometry/Generator/Shape/Basic/GenerateBoxCommand.h"
#include "Geometry/Generator/Shape/Basic/GenerateConeCommand.h"
#include "Geometry/Generator/Shape/Basic/GenerateCubeCommand.h"
#include "Geometry/Generator/Shape/Basic/GenerateCylinderCommand.h"
#include "Geometry/Generator/Shape/Basic/GenerateFrustumCommand.h"
#include "Geometry/Generator/Shape/Basic/GeneratePyramidCommand.h"
#include "Geometry/Generator/Shape/Basic/GenerateSphereCommand.h"
#include "Geometry/Generator/Shape/Basic/GenerateTorusCommand.h"
#include "Geometry/Generator/Shape/Complex/GenerateCapsuleCommand.h"
#include "Geometry/Generator/Shape/Complex/GenerateCubeWithHoleCommand.h"
#include "Geometry/Generator/Shape/Complex/GenerateLBracketCommand.h"
#include "Geometry/Generator/Shape/Complex/GenerateOctahedronCommand.h"
#include "Geometry/Generator/Shape/Complex/GeneratePlateWithHolesCommand.h"
#include "Geometry/Generator/Shape/Complex/GeneratePrismCommand.h"
#include "Geometry/Generator/Shape/Complex/GenerateSteppedBlockCommand.h"
#include "Geometry/Sdf/Commands/UpdateCurveSdfCommand.h"
#include "Geometry/Sdf/Commands/UpdateSdfAssetCommand.h"
#include "Geometry/Triangulation/Commands/CalculateConnectedComponentsCommand.h"
#include "Geometry/Triangulation/Commands/ClusterByNormalCommand.h"
#include "Geometry/Curve/Commands/CreateCurveAssetCommand.h"
#include "Geometry/Cad/ExtrudeCadFacesCommand.h"
#include "Geometry/GetAssetAABBCommand.h"
#include "Geometry/Curve/Commands/GetCurveAssetCommand.h"
#include "Geometry/GetProjectAABBCommand.h"
#include "Geometry/Triangulation/Commands/SimplifyMeshCommand.h"
#include "Geometry/Triangulation/Commands/SplitClustersToAssetsCommand.h"
#include "Geometry/Curve/Commands/UpdateCurvePointsCommand.h"
#include "Resources/Gradient/Commands/CreateColorGradientCommand.h"
#include "Resources/Gradient/Commands/CreateGradientCommand.h"
#include "Resources/Gradient/Commands/GetColorGradientCommand.h"
#include "Resources/Gradient/Commands/GetGradientCommand.h"
#include "Resources/Gradient/Commands/UpdateColorGradientCommand.h"
#include "Resources/Gradient/Commands/UpdateGradientCommand.h"
#include "Core/IO/LoadAssetCommand.h"
#include "Core/IO/LoadProjectCommand.h"
#include "Core/IO/SaveAssetCommand.h"
#include "Core/IO/SaveProjectCommand.h"
#include "Resources/Number/CreateConstantNumberCommand.h"
#include "Resources/Number/CreateTimeNumberCommand.h"
#include "Resources/Number/GetConstantNumberCommand.h"
#include "Resources/Number/UpdateConstantNumberCommand.h"
#include "Physics/RigidBody/CreateRigidBodyCommand.h"
#include "Physics/SoftBody/CreateSoftBodyCommand.h"
#include "Physics/RigidBody/GetRigidBodyCommand.h"
#include "Physics/SoftBody/GetSoftBodyCommand.h"
#include "Physics/Joint/Commands/CreateJointBreakCommand.h"
#include "Physics/Joint/Commands/CreateJointCommand.h"
#include "Physics/Joint/Commands/CreateJointLimitCommand.h"
#include "Physics/Joint/Commands/CreateJointMotorCommand.h"
#include "Physics/Joint/Commands/Get/GetJointBreakCommand.h"
#include "Physics/Joint/Commands/Get/GetJointCommand.h"
#include "Physics/Joint/Commands/Get/GetJointLimitCommand.h"
#include "Physics/Joint/Commands/Get/GetJointMotorCommand.h"
#include "Physics/Joint/Commands/Update/UpdateJointBreakCommand.h"
#include "Physics/Joint/Commands/Update/UpdateJointCommand.h"
#include "Physics/Joint/Commands/Update/UpdateJointLimitCommand.h"
#include "Physics/Joint/Commands/Update/UpdateJointMotorCommand.h"
#include "Physics/RigidBody/UpdateRigidBodyCommand.h"
#include "Physics/SoftBody/UpdateSoftBodyCommand.h"
#include "Workspace/Preferences/Queries/GetCameraPreferencesCommand.h"
#include "Workspace/Preferences/Queries/GetRenderPreferencesCommand.h"
#include "Workspace/Preferences/Queries/GetSVOPreferencesCommand.h"
#include "Workspace/Preferences/Queries/GetSdfPreferencesCommand.h"
#include "Workspace/Preferences/Queries/GetUIPreferencesCommand.h"
#include "Workspace/Preferences/Commands/UpdateCameraPreferencesCommand.h"
#include "Workspace/Preferences/Commands/UpdateRenderPreferencesCommand.h"
#include "Workspace/Preferences/Commands/UpdateSVOPreferencesCommand.h"
#include "Workspace/Preferences/Commands/UpdateSdfPreferencesCommand.h"
#include "Workspace/Preferences/Commands/UpdateUIPreferencesCommand.h"
#include "Workspace/Project/ClearProjectCommand.h"
#include "Workspace/Project/DuplicateAssetCommand.h"
#include "Workspace/Project/GetAssetCountCommand.h"
#include "Workspace/Project/GetAssetInfoCommand.h"
#include "Workspace/Project/GetAssetNamesCommand.h"
#include "Workspace/Project/GetAssetVisibilityCommand.h"
#include "Workspace/Project/GetAssetsCommand.h"
#include "Workspace/Project/RemoveAssetCommand.h"
#include "Workspace/Project/RenameAssetCommand.h"
#include "Workspace/Project/SetAssetVisibilityCommand.h"
#include "Core/Snapshot/GetProjectSnapshotCommand.h"
#include "Workspace/SceneGraph/Commands/ConnectNodeToPortCommand.h"
#include "Workspace/SceneGraph/Commands/ConnectPortsCommand.h"
#include "Workspace/SceneGraph/Commands/CreateNodeCommand.h"
#include "Workspace/SceneGraph/Commands/DisconnectPortsCommand.h"
#include "Workspace/SceneGraph/Queries/CanConnectPortsCommand.h"
#include "Workspace/SceneGraph/Queries/GetNodeConnectionsCommand.h"
#include "Workspace/SceneGraph/Queries/GetNodePortsCommand.h"
#include "Workspace/SceneGraph/Queries/GetPortConnectionCountCommand.h"
#include "Workspace/SceneGraph/Queries/GetPortOwnerCommand.h"
#include "Workspace/SceneGraph/Queries/GetSceneGraphCommand.h"
#include "Workspace/SceneGraph/Queries/GetTransformCommand.h"
#include "Workspace/SceneGraph/Commands/UpdateConnectionLocalOffsetCommand.h"
#include "Workspace/SceneGraph/Commands/UpdateConnectionParametersCommand.h"
#include "Workspace/Search/GetDocumentationCommand.h"
#include "Workspace/Search/SearchCommand.h"
#include "Workspace/Selection/Commands/ClearSelectionCommand.h"
#include "Workspace/Selection/Commands/GetAssetSelectionCommand.h"
#include "Workspace/Selection/Commands/GetSelectedAssetsCommand.h"
#include "Workspace/Selection/Commands/PickAssetCommand.h"
#include "Workspace/Selection/Commands/SelectAssetCommand.h"
#include "Workspace/Selection/Commands/SelectByRectCommand.h"
#include "Workspace/Task/CancelTaskCommand.h"
#include "Workspace/Task/GetActiveTasksCommand.h"
#include "Workspace/Task/GetTaskStateCommand.h"
#include "Resources/TextNote/CreateTextNoteCommand.h"
#include "Resources/TextNote/GetTextNoteCommand.h"
#include "Resources/TextNote/UpdateTextNoteCommand.h"
#include "Resources/Texture/Commands/GetTexturePreviewCommand.h"
#include "Workspace/Time/GetCurrentTimeCommand.h"
#include "Workspace/Time/StepTimeCommand.h"

#include <algorithm>

CommandFactory::CommandFactory()
{
    registerCommands();
}

CommandFactory::~CommandFactory() {}

std::unique_ptr<Command> CommandFactory::create(const std::string& type) const
{
    auto it = creators.find(type);
    if (it != creators.end() && it->second)
    {
        return it->second();
    }

    return nullptr;
}

std::vector<std::unique_ptr<Command>> CommandFactory::getAllCommands() const
{
    std::vector<std::unique_ptr<Command>> commands;
    for (const auto& name : registeredOrder)
    {
        auto it = creators.find(name);
        if (it != creators.end() && it->second)
        {
            auto cmd = it->second();
            if (cmd)
            {
                commands.push_back(std::move(cmd));
            }
        }
    }
    return commands;
}

void CommandFactory::registerCommand(const std::string& name, std::function<std::unique_ptr<Command>()> creator)
{
    if (std::find(registeredOrder.begin(), registeredOrder.end(), name) == registeredOrder.end())
    {
        registeredOrder.push_back(name);
    }
    creators[name] = std::move(creator);
}

void CommandFactory::registerCommands()
{
    registerCommand("RemoveAsset", []() { return std::make_unique<RemoveAssetCommand>(); });
    registerCommand("RenameAsset", []() { return std::make_unique<RenameAssetCommand>(); });
    registerCommand("DuplicateAsset", []() { return std::make_unique<DuplicateAssetCommand>(); });
    registerCommand("ClearProject", []() { return std::make_unique<ClearProjectCommand>(); });
    registerCommand("ConvertCadToStl", []() { return std::make_unique<ConvertCadToStlCommand>(); });
    registerCommand("ConvertCadToSvo", []() { return std::make_unique<ConvertCadToSvoCommand>(); });
    registerCommand("ConvertClusteringToCad", []() { return std::make_unique<ConvertClusteringToCadCommand>(); });
    registerCommand("ConvertSdfToStl", []() { return std::make_unique<ConvertSdfToStlCommand>(); });
    registerCommand("ConvertSdfToSvo", []() { return std::make_unique<ConvertSdfToSvoCommand>(); });
    registerCommand("ConvertStlToCad", []() { return std::make_unique<ConvertStlToCadCommand>(); });
    registerCommand("ConvertStlToSvo", []() { return std::make_unique<ConvertStlToSvoCommand>(); });
    registerCommand("ConvertSvoToStl", []() { return std::make_unique<ConvertSvoToStlCommand>(); });
    registerCommand("ConvertSvoToStlMarchingCubes", []() { return std::make_unique<ConvertSvoToStlMarchingCubesCommand>(); });
    registerCommand("ConvertSvoToStlSurfaceNets", []() { return std::make_unique<ConvertSvoToStlSurfaceNetsCommand>(); });
    registerCommand("ConvertVoxel1BitTo8Bit", []() { return std::make_unique<ConvertVoxel1BitTo8BitCommand>(); });
    registerCommand("ConvertVoxel8BitTo1Bit", []() { return std::make_unique<ConvertVoxel8BitTo1BitCommand>(); });
    registerCommand("GenerateCube", []() { return std::make_unique<GenerateCubeCommand>(); });
    registerCommand("GenerateBox", []() { return std::make_unique<GenerateBoxCommand>(); });
    registerCommand("GeneratePyramid", []() { return std::make_unique<GeneratePyramidCommand>(); });
    registerCommand("GenerateCylinder", []() { return std::make_unique<GenerateCylinderCommand>(); });
    registerCommand("GenerateCone", []() { return std::make_unique<GenerateConeCommand>(); });
    registerCommand("GenerateFrustum", []() { return std::make_unique<GenerateFrustumCommand>(); });
    registerCommand("GenerateSphere", []() { return std::make_unique<GenerateSphereCommand>(); });
    registerCommand("GenerateTorus", []() { return std::make_unique<GenerateTorusCommand>(); });
    registerCommand("GenerateCapsule", []() { return std::make_unique<GenerateCapsuleCommand>(); });
    registerCommand("GeneratePrism", []() { return std::make_unique<GeneratePrismCommand>(); });
    registerCommand("GenerateOctahedron", []() { return std::make_unique<GenerateOctahedronCommand>(); });
    registerCommand("GenerateCubeWithHole", []() { return std::make_unique<GenerateCubeWithHoleCommand>(); });
    registerCommand("GenerateLBracket", []() { return std::make_unique<GenerateLBracketCommand>(); });
    registerCommand("GenerateSteppedBlock", []() { return std::make_unique<GenerateSteppedBlockCommand>(); });
    registerCommand("GeneratePlateWithHoles", []() { return std::make_unique<GeneratePlateWithHolesCommand>(); });
    registerCommand("GenerateFunctionSdf", []() { return std::make_unique<GenerateFunctionSdfCommand>(); });
    registerCommand("GenerateFunctionSvo", []() { return std::make_unique<GenerateFunctionSvoCommand>(); });
    registerCommand("GenerateLandscape", []() { return std::make_unique<GenerateLandscapeCommand>(); });
    registerCommand("GetSdfData", []() { return std::make_unique<GetSdfDataCommand>(); });
    registerCommand("UpdateSdfAsset", []() { return std::make_unique<UpdateSdfAssetCommand>(); });
    registerCommand("LoadAsset", []() { return std::make_unique<LoadAssetCommand>(); });
    registerCommand("LoadProject", []() { return std::make_unique<LoadProjectCommand>(); });
    registerCommand("SaveAsset", []() { return std::make_unique<SaveAssetCommand>(); });
    registerCommand("SaveProject", []() { return std::make_unique<SaveProjectCommand>(); });
    registerCommand("UpdateCameraPreferences", []() { return std::make_unique<UpdateCameraPreferencesCommand>(); });
    registerCommand("UpdateUIPreferences", []() { return std::make_unique<UpdateUIPreferencesCommand>(); });
    registerCommand("UpdateRenderPreferences", []() { return std::make_unique<UpdateRenderPreferencesCommand>(); });
    registerCommand("UpdateSVOPreferences", []() { return std::make_unique<UpdateSVOPreferencesCommand>(); });
    registerCommand("UpdateSdfPreferences", []() { return std::make_unique<UpdateSdfPreferencesCommand>(); });
    registerCommand("GetAssetCount", []() { return std::make_unique<GetAssetCountCommand>(); });
    registerCommand("GetAssetInfo", []() { return std::make_unique<GetAssetInfoCommand>(); });
    registerCommand("GetTexturePreview", []() { return std::make_unique<GetTexturePreviewCommand>(); });
    registerCommand("GetAssetNames", []() { return std::make_unique<GetAssetNamesCommand>(); });
    registerCommand("GetAssetVisibility", []() { return std::make_unique<GetAssetVisibilityCommand>(); });
    registerCommand("GetAssets", []() { return std::make_unique<GetAssetsCommand>(); });
    registerCommand("GetProjectSnapshot", []() { return std::make_unique<GetProjectSnapshotCommand>(); });
    registerCommand("SetAssetVisibility", []() { return std::make_unique<SetAssetVisibilityCommand>(); });
    registerCommand("CreateTextNote", []() { return std::make_unique<CreateTextNoteCommand>(); });
    registerCommand("GetTextNote", []() { return std::make_unique<GetTextNoteCommand>(); });
    registerCommand("UpdateTextNote", []() { return std::make_unique<UpdateTextNoteCommand>(); });
    registerCommand("CreateColorTable", []() { return std::make_unique<CreateColorTableCommand>(); });
    registerCommand("GetColorTable", []() { return std::make_unique<GetColorTableCommand>(); });
    registerCommand("UpdateColorTable", []() { return std::make_unique<UpdateColorTableCommand>(); });
    registerCommand("CreateMaterial", []() { return std::make_unique<CreateMaterialCommand>(); });
    registerCommand("GetMaterial", []() { return std::make_unique<GetMaterialCommand>(); });
    registerCommand("UpdateMaterial", []() { return std::make_unique<UpdateMaterialCommand>(); });
    registerCommand("CreateCollisionShape", []() { return std::make_unique<CreateCollisionShapeCommand>(); });
    registerCommand("GetCollisionShape", []() { return std::make_unique<GetCollisionShapeCommand>(); });
    registerCommand("UpdateCollisionShape", []() { return std::make_unique<UpdateCollisionShapeCommand>(); });
    registerCommand("CreateBoxRegion", []() { return std::make_unique<CreateBoxRegionCommand>(); });
    registerCommand("GetBoxRegion", []() { return std::make_unique<GetBoxRegionCommand>(); });
    registerCommand("UpdateBoxRegion", []() { return std::make_unique<UpdateBoxRegionCommand>(); });
    registerCommand("CreateGradient", []() { return std::make_unique<CreateGradientCommand>(); });
    registerCommand("GetGradient", []() { return std::make_unique<GetGradientCommand>(); });
    registerCommand("UpdateGradient", []() { return std::make_unique<UpdateGradientCommand>(); });
    registerCommand("CreateColorGradient", []() { return std::make_unique<CreateColorGradientCommand>(); });
    registerCommand("GetColorGradient", []() { return std::make_unique<GetColorGradientCommand>(); });
    registerCommand("UpdateColorGradient", []() { return std::make_unique<UpdateColorGradientCommand>(); });
    registerCommand("CreateSplitCurve", []() { return std::make_unique<CreateSplitCurveCommand>(); });
    registerCommand("GetSplitCurve", []() { return std::make_unique<GetSplitCurveCommand>(); });
    registerCommand("UpdateSplitCurve", []() { return std::make_unique<UpdateSplitCurveCommand>(); });
    registerCommand("CreateConstantNumber", []() { return std::make_unique<CreateConstantNumberCommand>(); });
    registerCommand("GetConstantNumber", []() { return std::make_unique<GetConstantNumberCommand>(); });
    registerCommand("UpdateConstantNumber", []() { return std::make_unique<UpdateConstantNumberCommand>(); });
    registerCommand("CreateTimeNumber", []() { return std::make_unique<CreateTimeNumberCommand>(); });
    registerCommand("GetSdfBindings", []() { return std::make_unique<GetSdfBindingsCommand>(); });
    registerCommand("CreateCurveSdf", []() { return std::make_unique<CreateCurveSdfCommand>(); });
    registerCommand("GetCurveSdf", []() { return std::make_unique<GetCurveSdfCommand>(); });
    registerCommand("UpdateCurveSdf", []() { return std::make_unique<UpdateCurveSdfCommand>(); });
    registerCommand("CreateRigidBody", []() { return std::make_unique<CreateRigidBodyCommand>(); });
    registerCommand("GetRigidBody", []() { return std::make_unique<GetRigidBodyCommand>(); });
    registerCommand("UpdateRigidBody", []() { return std::make_unique<UpdateRigidBodyCommand>(); });
    registerCommand("CreateSoftBody", []() { return std::make_unique<CreateSoftBodyCommand>(); });
    registerCommand("GetSoftBody", []() { return std::make_unique<GetSoftBodyCommand>(); });
    registerCommand("UpdateSoftBody", []() { return std::make_unique<UpdateSoftBodyCommand>(); });
    registerCommand("CreateJoint", []() { return std::make_unique<CreateJointCommand>(); });
    registerCommand("GetJoint", []() { return std::make_unique<GetJointCommand>(); });
    registerCommand("UpdateJoint", []() { return std::make_unique<UpdateJointCommand>(); });
    registerCommand("CreateJointLimit", []() { return std::make_unique<CreateJointLimitCommand>(); });
    registerCommand("GetJointLimit", []() { return std::make_unique<GetJointLimitCommand>(); });
    registerCommand("UpdateJointLimit", []() { return std::make_unique<UpdateJointLimitCommand>(); });
    registerCommand("CreateJointMotor", []() { return std::make_unique<CreateJointMotorCommand>(); });
    registerCommand("GetJointMotor", []() { return std::make_unique<GetJointMotorCommand>(); });
    registerCommand("UpdateJointMotor", []() { return std::make_unique<UpdateJointMotorCommand>(); });
    registerCommand("CreateJointBreak", []() { return std::make_unique<CreateJointBreakCommand>(); });
    registerCommand("GetJointBreak", []() { return std::make_unique<GetJointBreakCommand>(); });
    registerCommand("UpdateJointBreak", []() { return std::make_unique<UpdateJointBreakCommand>(); });
    registerCommand("GetCameraPreferences", []() { return std::make_unique<GetCameraPreferencesCommand>(); });
    registerCommand("GetRenderPreferences", []() { return std::make_unique<GetRenderPreferencesCommand>(); });
    registerCommand("GetSVOPreferences", []() { return std::make_unique<GetSVOPreferencesCommand>(); });
    registerCommand("GetSdfPreferences", []() { return std::make_unique<GetSdfPreferencesCommand>(); });
    registerCommand("GetUIPreferences", []() { return std::make_unique<GetUIPreferencesCommand>(); });
    registerCommand("GetActiveTasks", []() { return std::make_unique<GetActiveTasksCommand>(); });
    registerCommand("GetTaskState", []() { return std::make_unique<GetTaskStateCommand>(); });
    registerCommand("CancelTask", []() { return std::make_unique<CancelTaskCommand>(); });
    registerCommand("CalculateConnectedComponents", []() { return std::make_unique<CalculateConnectedComponentsCommand>(); });
    registerCommand("ClusterByNormal", []() { return std::make_unique<ClusterByNormalCommand>(); });
    registerCommand("CreateCurveAsset", []() { return std::make_unique<CreateCurveAssetCommand>(); });
    registerCommand("ExtrudeCadFaces", []() { return std::make_unique<ExtrudeCadFacesCommand>(); });
    registerCommand("GetCurveAsset", []() { return std::make_unique<GetCurveAssetCommand>(); });
    registerCommand("UpdateCurvePoints", []() { return std::make_unique<UpdateCurvePointsCommand>(); });
    registerCommand("SimplifyMesh", []() { return std::make_unique<SimplifyMeshCommand>(); });
    registerCommand("SplitClustersToAssets", []() { return std::make_unique<SplitClustersToAssetsCommand>(); });
    registerCommand("GetAssetAABB", []() { return std::make_unique<GetAssetAABBCommand>(); });
    registerCommand("GetProjectAABB", []() { return std::make_unique<GetProjectAABBCommand>(); });
    registerCommand("Search", []() { return std::make_unique<SearchCommand>(); });
    registerCommand("GetDocumentation", []() { return std::make_unique<GetDocumentationCommand>(); });
    registerCommand("SelectAsset", []() { return std::make_unique<SelectAssetCommand>(); });
    registerCommand("SelectByRect", []() { return std::make_unique<SelectByRectCommand>(); });
    registerCommand("ClearSelection", []() { return std::make_unique<ClearSelectionCommand>(); });
    registerCommand("GetAssetSelection", []() { return std::make_unique<GetAssetSelectionCommand>(); });
    registerCommand("GetSelectedAssets", []() { return std::make_unique<GetSelectedAssetsCommand>(); });
    registerCommand("PickAsset", []() { return std::make_unique<PickAssetCommand>(); });
    registerCommand("StepTime", []() { return std::make_unique<StepTimeCommand>(); });
    registerCommand("GetCurrentTime", []() { return std::make_unique<GetCurrentTimeCommand>(); });
    registerCommand("ConnectNodeToPort", []() { return std::make_unique<ConnectNodeToPortCommand>(); });
    registerCommand("ConnectPorts", []() { return std::make_unique<ConnectPortsCommand>(); });
    registerCommand("CreateNode", []() { return std::make_unique<CreateNodeCommand>(); });
    registerCommand("DisconnectPorts", []() { return std::make_unique<DisconnectPortsCommand>(); });
    registerCommand("UpdateConnectionLocalOffset", []() { return std::make_unique<UpdateConnectionLocalOffsetCommand>(); });
    registerCommand("UpdateConnectionParameters", []() { return std::make_unique<UpdateConnectionParametersCommand>(); });
    registerCommand("GetSceneGraph", []() { return std::make_unique<GetSceneGraphCommand>(); });
    registerCommand("GetNodePorts", []() { return std::make_unique<GetNodePortsCommand>(); });
    registerCommand("GetNodeConnections", []() { return std::make_unique<GetNodeConnectionsCommand>(); });
    registerCommand("GetPortConnectionCount", []() { return std::make_unique<GetPortConnectionCountCommand>(); });
    registerCommand("GetPortOwner", []() { return std::make_unique<GetPortOwnerCommand>(); });
    registerCommand("CanConnectPorts", []() { return std::make_unique<CanConnectPortsCommand>(); });
    registerCommand("GetTransform", []() { return std::make_unique<GetTransformCommand>(); });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CommandFactory/DefaultRegisteredCommands")
{
    CommandFactory factory;
    CHECK(factory.create("NonExistent") == nullptr);
    CHECK(factory.create("RemoveAsset") != nullptr);
    CHECK(factory.create("RenameAsset") != nullptr);
    CHECK(factory.create("DuplicateAsset") != nullptr);
    CHECK(factory.create("ClearProject") != nullptr);
    CHECK(factory.create("GetAssetCount") != nullptr);
    CHECK(factory.create("GetAssetInfo") != nullptr);
    CHECK(factory.create("GetAssetNames") != nullptr);
    CHECK(factory.create("GetAssetVisibility") != nullptr);
    CHECK(factory.create("GetAssets") != nullptr);
    CHECK(factory.create("SetAssetVisibility") != nullptr);
    CHECK(factory.create("GetCameraPreferences") != nullptr);
    CHECK(factory.create("GetRenderPreferences") != nullptr);
    CHECK(factory.create("GetSVOPreferences") != nullptr);
    CHECK(factory.create("GetSdfPreferences") != nullptr);
    CHECK(factory.create("GetUIPreferences") != nullptr);
    CHECK(factory.create("GetActiveTasks") != nullptr);
    CHECK(factory.create("GetTaskState") != nullptr);
    CHECK(factory.create("CancelTask") != nullptr);
    CHECK(factory.create("GetAssetAABB") != nullptr);
    CHECK(factory.create("GetProjectAABB") != nullptr);
    CHECK(factory.create("ConvertCadToStl") != nullptr);
    CHECK(factory.create("ConvertCadToSvo") != nullptr);
    CHECK(factory.create("ConvertStlToSvo") != nullptr);
    CHECK(factory.create("ConvertSvoToStl") != nullptr);
    CHECK(factory.create("ConvertSvoToStlMarchingCubes") != nullptr);
    CHECK(factory.create("ConvertSvoToStlSurfaceNets") != nullptr);
    CHECK(factory.create("ConvertVoxel1BitTo8Bit") != nullptr);
    CHECK(factory.create("ConvertVoxel8BitTo1Bit") != nullptr);
    CHECK(factory.create("GenerateLandscape") != nullptr);
    CHECK(factory.create("LoadAsset") != nullptr);
    CHECK(factory.create("LoadProject") != nullptr);
    CHECK(factory.create("SaveAsset") != nullptr);
    CHECK(factory.create("SaveProject") != nullptr);
    CHECK(factory.create("UpdateCameraPreferences") != nullptr);
    CHECK(factory.create("UpdateUIPreferences") != nullptr);
    CHECK(factory.create("UpdateRenderPreferences") != nullptr);
    CHECK(factory.create("UpdateSVOPreferences") != nullptr);
    CHECK(factory.create("UpdateSdfPreferences") != nullptr);
    CHECK(factory.create("Search") != nullptr);
    CHECK(factory.create("GetDocumentation") != nullptr);
    CHECK(factory.create("SelectAsset") != nullptr);
    CHECK(factory.create("ClearSelection") != nullptr);
    CHECK(factory.create("GetAssetSelection") != nullptr);
    CHECK(factory.create("GetSelectedAssets") != nullptr);
    CHECK(factory.create("PickAsset") != nullptr);
    CHECK(factory.create("CalculateConnectedComponents") != nullptr);
    CHECK(factory.create("ClusterByNormal") != nullptr);
    CHECK(factory.create("SimplifyMesh") != nullptr);
    CHECK(factory.create("SplitClustersToAssets") != nullptr);
    CHECK(factory.create("ConvertClusteringToCad") != nullptr);
    CHECK(factory.create("GenerateCube") != nullptr);
    CHECK(factory.create("GenerateBox") != nullptr);
    CHECK(factory.create("GenerateSphere") != nullptr);
    CHECK(factory.create("GenerateFunctionSdf") != nullptr);
    CHECK(factory.create("GenerateFunctionSvo") != nullptr);
    CHECK(factory.create("GetSdfData") != nullptr);
    CHECK(factory.create("UpdateSdfAsset") != nullptr);
    CHECK(factory.create("ConvertSdfToStl") != nullptr);
    CHECK(factory.create("ConvertSdfToSvo") != nullptr);
    CHECK(factory.create("StepTime") != nullptr);
    CHECK(factory.create("GetCurrentTime") != nullptr);
    CHECK(factory.create("ConnectPorts") != nullptr);
    CHECK(factory.create("DisconnectPorts") != nullptr);
    CHECK(factory.create("UpdateConnectionParameters") != nullptr);
    CHECK(factory.create("GetSceneGraph") != nullptr);
    CHECK(factory.create("GetNodePorts") != nullptr);
    CHECK(factory.create("GetNodeConnections") != nullptr);
    CHECK(factory.create("CanConnectPorts") != nullptr);
    CHECK(factory.create("GetTransform") != nullptr);
    CHECK(factory.create("CreateTextNote") != nullptr);
    CHECK(factory.create("GetTextNote") != nullptr);
    CHECK(factory.create("UpdateTextNote") != nullptr);
    CHECK(factory.create("CreateColorTable") != nullptr);
    CHECK(factory.create("GetColorTable") != nullptr);
    CHECK(factory.create("UpdateColorTable") != nullptr);
    CHECK(factory.create("CreateMaterial") != nullptr);
    CHECK(factory.create("GetMaterial") != nullptr);
    CHECK(factory.create("UpdateMaterial") != nullptr);
    CHECK(factory.create("CreateBoxRegion") != nullptr);
    CHECK(factory.create("GetBoxRegion") != nullptr);
    CHECK(factory.create("UpdateBoxRegion") != nullptr);
    CHECK(factory.create("CreateGradient") != nullptr);
    CHECK(factory.create("GetGradient") != nullptr);
    CHECK(factory.create("UpdateGradient") != nullptr);
    CHECK(factory.create("CreateColorGradient") != nullptr);
    CHECK(factory.create("GetColorGradient") != nullptr);
    CHECK(factory.create("UpdateColorGradient") != nullptr);
    CHECK(factory.create("CreateSplitCurve") != nullptr);
    CHECK(factory.create("GetSplitCurve") != nullptr);
    CHECK(factory.create("UpdateSplitCurve") != nullptr);
    CHECK(factory.create("CreateCollisionShape") != nullptr);
    CHECK(factory.create("GetCollisionShape") != nullptr);
    CHECK(factory.create("UpdateCollisionShape") != nullptr);
    CHECK(factory.create("CreateRigidBody") != nullptr);
    CHECK(factory.create("GetRigidBody") != nullptr);
    CHECK(factory.create("UpdateRigidBody") != nullptr);
    CHECK(factory.create("CreateSoftBody") != nullptr);
    CHECK(factory.create("GetSoftBody") != nullptr);
    CHECK(factory.create("UpdateSoftBody") != nullptr);
    CHECK(factory.create("CreateJoint") != nullptr);
    CHECK(factory.create("CreateJointLimit") != nullptr);
    CHECK(factory.create("CreateJointMotor") != nullptr);
    CHECK(factory.create("CreateJointBreak") != nullptr);
    CHECK(factory.create("GetJoint") != nullptr);
    CHECK(factory.create("UpdateJoint") != nullptr);
    CHECK(factory.create("GetJointLimit") != nullptr);
    CHECK(factory.create("UpdateJointLimit") != nullptr);
    CHECK(factory.create("GetJointMotor") != nullptr);
    CHECK(factory.create("UpdateJointMotor") != nullptr);
    CHECK(factory.create("GetJointBreak") != nullptr);
    CHECK(factory.create("UpdateJointBreak") != nullptr);
    CHECK(factory.create("SelectByRect") != nullptr);
    CHECK(factory.create("CreateCurveAsset") != nullptr);
    CHECK(factory.create("ExtrudeCadFaces") != nullptr);
    CHECK(factory.create("GetCurveAsset") != nullptr);
    CHECK(factory.create("UpdateCurvePoints") != nullptr);
    CHECK(factory.create("CreateNode") != nullptr);
    CHECK(factory.create("UpdateConnectionLocalOffset") != nullptr);
    CHECK(factory.create("ConnectNodeToPort") != nullptr);
    CHECK(factory.create("GetPortConnectionCount") != nullptr);
    CHECK(factory.create("GetTexturePreview") != nullptr);
    CHECK(factory.create("CreateConstantNumber") != nullptr);
    CHECK(factory.create("GetConstantNumber") != nullptr);
    CHECK(factory.create("UpdateConstantNumber") != nullptr);
    CHECK(factory.create("CreateTimeNumber") != nullptr);
    CHECK(factory.create("GetSdfBindings") != nullptr);
    CHECK(factory.create("CreateCurveSdf") != nullptr);
    CHECK(factory.create("GetCurveSdf") != nullptr);
    CHECK(factory.create("UpdateCurveSdf") != nullptr);
    CHECK(factory.create("GetProjectSnapshot") != nullptr);
    CHECK(factory.getAllCommands().size() == 144);
}
#endif
