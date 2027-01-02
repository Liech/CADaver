#include "Core/Execution/CommandFactory.h"

#include "Core/IO/LoadAssetCommand.h"
#include "Core/IO/LoadProjectCommand.h"
#include "Geometry/Cad/ExtrudeCadFacesCommand.h"
#include "Geometry/Cad/SplitCadEdgeCommand.h"
#include "Geometry/Cad/SplitCadFaceCommand.h"
#include "Geometry/Conversion/Commands/ConvertCadToStlCommand.h"
#include "Geometry/Conversion/Commands/ConvertClusteringToCadCommand.h"
#include "Geometry/Conversion/Commands/ConvertSdfToStlCommand.h"
#include "Geometry/Conversion/Commands/ConvertStlToCadCommand.h"
#include "Geometry/Conversion/Commands/ConvertSvoToStlCommand.h"
#include "Geometry/Conversion/Commands/ConvertSvoToStlMarchingCubesCommand.h"
#include "Geometry/Conversion/Commands/ConvertSvoToStlSurfaceNetsCommand.h"
#include "Geometry/Conversion/Commands/Voxel/ConvertCadToSvoCommand.h"
#include "Geometry/Conversion/Commands/Voxel/ConvertSdfToSvoCommand.h"
#include "Geometry/Conversion/Commands/Voxel/ConvertStlToSvoCommand.h"
#include "Geometry/Conversion/Commands/Voxel/ConvertVoxel1BitTo8BitCommand.h"
#include "Geometry/Conversion/Commands/Voxel/ConvertVoxel8BitTo1BitCommand.h"
#include "Geometry/Curve/Commands/CreateCurveAssetCommand.h"
#include "Geometry/Curve/Commands/CreateSplitCurveCommand.h"
#include "Geometry/Curve/Commands/UpdateCurvePointsCommand.h"
#include "Geometry/Curve/Commands/UpdateSplitCurveCommand.h"
#include "Geometry/Generator/GenerateCurveSdfCommand.h"
#include "Geometry/Generator/GenerateFunctionSdfCommand.h"
#include "Geometry/Generator/GenerateFunctionSvoCommand.h"
#include "Geometry/Generator/GenerateLandscapeCommand.h"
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
#include "Geometry/Sdf/Commands/CreateCurveSdfCommand.h"
#include "Geometry/Sdf/Commands/CreateSdfCommand.h"
#include "Geometry/Sdf/Commands/UpdateCurveSdfCommand.h"
#include "Geometry/Sdf/Commands/UpdateSdfAssetCommand.h"
#include "Geometry/Triangulation/Commands/CalculateConnectedComponentsCommand.h"
#include "Geometry/Triangulation/Commands/ClusterByNormalCommand.h"
#include "Geometry/Triangulation/Commands/SimplifyMeshCommand.h"
#include "Geometry/Triangulation/Commands/SplitClustersToAssetsCommand.h"
#include "Physics/CollisionShape/CreateCollisionShapeCommand.h"
#include "Physics/CollisionShape/UpdateCollisionShapeCommand.h"
#include "Physics/Joint/Commands/CreateJointBreakCommand.h"
#include "Physics/Joint/Commands/CreateJointCommand.h"
#include "Physics/Joint/Commands/CreateJointLimitCommand.h"
#include "Physics/Joint/Commands/CreateJointMotorCommand.h"
#include "Physics/Joint/Commands/Update/UpdateJointBreakCommand.h"
#include "Physics/Joint/Commands/Update/UpdateJointCommand.h"
#include "Physics/Joint/Commands/Update/UpdateJointLimitCommand.h"
#include "Physics/Joint/Commands/Update/UpdateJointMotorCommand.h"
#include "Physics/RigidBody/CreateRigidBodyCommand.h"
#include "Physics/RigidBody/UpdateRigidBodyCommand.h"
#include "Physics/SoftBody/CreateSoftBodyCommand.h"
#include "Physics/SoftBody/UpdateSoftBodyCommand.h"
#include "Region/CreateBoxRegionCommand.h"
#include "Region/Rect/CreateRectRegionCommand.h"
#include "Region/Rect/UpdateRectRegionCommand.h"
#include "Region/UpdateBoxRegionCommand.h"
#include "Resources/ColorTable/CreateColorTableCommand.h"
#include "Resources/ColorTable/UpdateColorTableCommand.h"
#include "Resources/Gradient/Commands/CreateColorGradientCommand.h"
#include "Resources/Gradient/Commands/CreateGradientCommand.h"
#include "Resources/Gradient/Commands/UpdateColorGradientCommand.h"
#include "Resources/Gradient/Commands/UpdateGradientCommand.h"
#include "Resources/Material/CreateMaterialCommand.h"
#include "Resources/Material/UpdateMaterialCommand.h"
#include "Resources/Number/CreateConstantNumberCommand.h"
#include "Resources/Number/CreateTimeNumberCommand.h"
#include "Resources/Number/UpdateConstantNumberCommand.h"
#include "Resources/TextNote/CreateTextNoteCommand.h"
#include "Resources/TextNote/UpdateTextNoteCommand.h"
#include "Workspace/Project/ClearProjectCommand.h"
#include "Workspace/Project/DuplicateAssetCommand.h"
#include "Workspace/Project/RemoveAssetCommand.h"
#include "Workspace/Project/RenameAssetCommand.h"
#include "Workspace/Project/SetAssetVisibilityCommand.h"
#include "Workspace/SceneGraph/Commands/ConnectNodeToPortCommand.h"
#include "Workspace/SceneGraph/Commands/ConnectPortsCommand.h"
#include "Workspace/SceneGraph/Commands/CreateNodeCommand.h"
#include "Workspace/SceneGraph/Commands/DisconnectPortsCommand.h"
#include "Workspace/SceneGraph/Commands/UpdateConnectionLocalOffsetCommand.h"
#include "Workspace/SceneGraph/Commands/UpdateConnectionParametersCommand.h"
#include "Workspace/StepTimeCommand.h"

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
    registerCommand("GenerateCurveSdf", []() { return std::make_unique<GenerateCurveSdfCommand>(); });
    registerCommand("GenerateFunctionSdf", []() { return std::make_unique<GenerateFunctionSdfCommand>(); });
    registerCommand("GenerateFunctionSvo", []() { return std::make_unique<GenerateFunctionSvoCommand>(); });
    registerCommand("GenerateLandscape", []() { return std::make_unique<GenerateLandscapeCommand>(); });
    registerCommand("UpdateSdfAsset", []() { return std::make_unique<UpdateSdfAssetCommand>(); });
    registerCommand("LoadAsset", []() { return std::make_unique<LoadAssetCommand>(); });
    registerCommand("LoadProject", []() { return std::make_unique<LoadProjectCommand>(); });
    registerCommand("SetAssetVisibility", []() { return std::make_unique<SetAssetVisibilityCommand>(); });
    registerCommand("CreateTextNote", []() { return std::make_unique<CreateTextNoteCommand>(); });
    registerCommand("UpdateTextNote", []() { return std::make_unique<UpdateTextNoteCommand>(); });
    registerCommand("CreateColorTable", []() { return std::make_unique<CreateColorTableCommand>(); });
    registerCommand("UpdateColorTable", []() { return std::make_unique<UpdateColorTableCommand>(); });
    registerCommand("CreateMaterial", []() { return std::make_unique<CreateMaterialCommand>(); });
    registerCommand("UpdateMaterial", []() { return std::make_unique<UpdateMaterialCommand>(); });
    registerCommand("CreateCollisionShape", []() { return std::make_unique<CreateCollisionShapeCommand>(); });
    registerCommand("UpdateCollisionShape", []() { return std::make_unique<UpdateCollisionShapeCommand>(); });
    registerCommand("CreateBoxRegion", []() { return std::make_unique<CreateBoxRegionCommand>(); });
    registerCommand("UpdateBoxRegion", []() { return std::make_unique<UpdateBoxRegionCommand>(); });
    registerCommand("CreateRectRegion", []() { return std::make_unique<CreateRectRegionCommand>(); });
    registerCommand("UpdateRectRegion", []() { return std::make_unique<UpdateRectRegionCommand>(); });
    registerCommand("CreateGradient", []() { return std::make_unique<CreateGradientCommand>(); });
    registerCommand("UpdateGradient", []() { return std::make_unique<UpdateGradientCommand>(); });
    registerCommand("CreateColorGradient", []() { return std::make_unique<CreateColorGradientCommand>(); });
    registerCommand("UpdateColorGradient", []() { return std::make_unique<UpdateColorGradientCommand>(); });
    registerCommand("CreateSplitCurve", []() { return std::make_unique<CreateSplitCurveCommand>(); });
    registerCommand("UpdateSplitCurve", []() { return std::make_unique<UpdateSplitCurveCommand>(); });
    registerCommand("CreateConstantNumber", []() { return std::make_unique<CreateConstantNumberCommand>(); });
    registerCommand("UpdateConstantNumber", []() { return std::make_unique<UpdateConstantNumberCommand>(); });
    registerCommand("CreateTimeNumber", []() { return std::make_unique<CreateTimeNumberCommand>(); });
    registerCommand("CreateCurveSdf", []() { return std::make_unique<CreateCurveSdfCommand>(); });
    registerCommand("CreateSdf", []() { return std::make_unique<CreateSdfCommand>(); });
    registerCommand("UpdateCurveSdf", []() { return std::make_unique<UpdateCurveSdfCommand>(); });
    registerCommand("CreateRigidBody", []() { return std::make_unique<CreateRigidBodyCommand>(); });
    registerCommand("UpdateRigidBody", []() { return std::make_unique<UpdateRigidBodyCommand>(); });
    registerCommand("CreateSoftBody", []() { return std::make_unique<CreateSoftBodyCommand>(); });
    registerCommand("UpdateSoftBody", []() { return std::make_unique<UpdateSoftBodyCommand>(); });
    registerCommand("CreateJoint", []() { return std::make_unique<CreateJointCommand>(); });
    registerCommand("UpdateJoint", []() { return std::make_unique<UpdateJointCommand>(); });
    registerCommand("CreateJointLimit", []() { return std::make_unique<CreateJointLimitCommand>(); });
    registerCommand("UpdateJointLimit", []() { return std::make_unique<UpdateJointLimitCommand>(); });
    registerCommand("CreateJointMotor", []() { return std::make_unique<CreateJointMotorCommand>(); });
    registerCommand("UpdateJointMotor", []() { return std::make_unique<UpdateJointMotorCommand>(); });
    registerCommand("CreateJointBreak", []() { return std::make_unique<CreateJointBreakCommand>(); });
    registerCommand("UpdateJointBreak", []() { return std::make_unique<UpdateJointBreakCommand>(); });
    registerCommand("CalculateConnectedComponents", []() { return std::make_unique<CalculateConnectedComponentsCommand>(); });
    registerCommand("ClusterByNormal", []() { return std::make_unique<ClusterByNormalCommand>(); });
    registerCommand("CreateCurveAsset", []() { return std::make_unique<CreateCurveAssetCommand>(); });
    registerCommand("ExtrudeCadFaces", []() { return std::make_unique<ExtrudeCadFacesCommand>(); });
    registerCommand("SplitCadEdge", []() { return std::make_unique<SplitCadEdgeCommand>(); });
    registerCommand("SplitCadFace", []() { return std::make_unique<SplitCadFaceCommand>(); });
    registerCommand("UpdateCurvePoints", []() { return std::make_unique<UpdateCurvePointsCommand>(); });
    registerCommand("SimplifyMesh", []() { return std::make_unique<SimplifyMeshCommand>(); });
    registerCommand("SplitClustersToAssets", []() { return std::make_unique<SplitClustersToAssetsCommand>(); });
    registerCommand("StepTime", []() { return std::make_unique<StepTimeCommand>(); });
    registerCommand("ConnectNodeToPort", []() { return std::make_unique<ConnectNodeToPortCommand>(); });
    registerCommand("ConnectPorts", []() { return std::make_unique<ConnectPortsCommand>(); });
    registerCommand("CreateNode", []() { return std::make_unique<CreateNodeCommand>(); });
    registerCommand("DisconnectPorts", []() { return std::make_unique<DisconnectPortsCommand>(); });
    registerCommand("UpdateConnectionLocalOffset", []() { return std::make_unique<UpdateConnectionLocalOffsetCommand>(); });
    registerCommand("UpdateConnectionParameters", []() { return std::make_unique<UpdateConnectionParametersCommand>(); });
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
    CHECK(factory.create("GetAssetCount") == nullptr);
    CHECK(factory.create("GetAssets") == nullptr);
    CHECK(factory.create("SaveAsset") == nullptr);
    CHECK(factory.create("SaveProject") == nullptr);
    CHECK(factory.create("SetAssetVisibility") != nullptr);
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
    CHECK(factory.create("CalculateConnectedComponents") != nullptr);
    CHECK(factory.create("ClusterByNormal") != nullptr);
    CHECK(factory.create("SimplifyMesh") != nullptr);
    CHECK(factory.create("SplitClustersToAssets") != nullptr);
    CHECK(factory.create("ConvertClusteringToCad") != nullptr);
    CHECK(factory.create("GenerateCube") != nullptr);
    CHECK(factory.create("GenerateBox") != nullptr);
    CHECK(factory.create("GenerateSphere") != nullptr);
    CHECK(factory.create("GenerateCurveSdf") != nullptr);
    CHECK(factory.create("GenerateFunctionSdf") != nullptr);
    CHECK(factory.create("GenerateFunctionSvo") != nullptr);
    CHECK(factory.create("UpdateSdfAsset") != nullptr);
    CHECK(factory.create("ConvertSdfToStl") != nullptr);
    CHECK(factory.create("ConvertSdfToSvo") != nullptr);
    CHECK(factory.create("StepTime") != nullptr);
    CHECK(factory.create("ConnectPorts") != nullptr);
    CHECK(factory.create("DisconnectPorts") != nullptr);
    CHECK(factory.create("UpdateConnectionParameters") != nullptr);
    CHECK(factory.create("CreateTextNote") != nullptr);
    CHECK(factory.create("UpdateTextNote") != nullptr);
    CHECK(factory.create("CreateColorTable") != nullptr);
    CHECK(factory.create("UpdateColorTable") != nullptr);
    CHECK(factory.create("CreateMaterial") != nullptr);
    CHECK(factory.create("UpdateMaterial") != nullptr);
    CHECK(factory.create("CreateBoxRegion") != nullptr);
    CHECK(factory.create("UpdateBoxRegion") != nullptr);
    CHECK(factory.create("CreateRectRegion") != nullptr);
    CHECK(factory.create("UpdateRectRegion") != nullptr);
    CHECK(factory.create("CreateGradient") != nullptr);
    CHECK(factory.create("UpdateGradient") != nullptr);
    CHECK(factory.create("CreateColorGradient") != nullptr);
    CHECK(factory.create("UpdateColorGradient") != nullptr);
    CHECK(factory.create("CreateSplitCurve") != nullptr);
    CHECK(factory.create("UpdateSplitCurve") != nullptr);
    CHECK(factory.create("CreateCollisionShape") != nullptr);
    CHECK(factory.create("UpdateCollisionShape") != nullptr);
    CHECK(factory.create("CreateRigidBody") != nullptr);
    CHECK(factory.create("UpdateRigidBody") != nullptr);
    CHECK(factory.create("CreateSoftBody") != nullptr);
    CHECK(factory.create("UpdateSoftBody") != nullptr);
    CHECK(factory.create("CreateJoint") != nullptr);
    CHECK(factory.create("CreateJointLimit") != nullptr);
    CHECK(factory.create("CreateJointMotor") != nullptr);
    CHECK(factory.create("CreateJointBreak") != nullptr);
    CHECK(factory.create("UpdateJoint") != nullptr);
    CHECK(factory.create("UpdateJointLimit") != nullptr);
    CHECK(factory.create("UpdateJointMotor") != nullptr);
    CHECK(factory.create("UpdateJointBreak") != nullptr);
    CHECK(factory.create("CreateCurveAsset") != nullptr);
    CHECK(factory.create("ExtrudeCadFaces") != nullptr);
    CHECK(factory.create("SplitCadEdge") != nullptr);
    CHECK(factory.create("SplitCadFace") != nullptr);
    CHECK(factory.create("UpdateCurvePoints") != nullptr);
    CHECK(factory.create("CreateNode") != nullptr);
    CHECK(factory.create("UpdateConnectionLocalOffset") != nullptr);
    CHECK(factory.create("ConnectNodeToPort") != nullptr);
    CHECK(factory.create("CreateConstantNumber") != nullptr);
    CHECK(factory.create("UpdateConstantNumber") != nullptr);
    CHECK(factory.create("CreateTimeNumber") != nullptr);
    CHECK(factory.create("CreateCurveSdf") != nullptr);
    CHECK(factory.create("CreateSdf") != nullptr);
    CHECK(factory.create("UpdateCurveSdf") != nullptr);
    CHECK(factory.getAllCommands().size() == 91);
}
#endif
