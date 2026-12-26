#include "Windows/ProjectExplorer/Cards/AssetCardFactory.h"

#include "Windows/ProjectExplorer/Cards/ColorGradientAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/BoxRegionAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/CadAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/CurveSdfAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/SdfAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/SplitCurveAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/TriangulationAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/VoxelAsset1BitCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/VoxelAsset8BitCard.h"
#include "Windows/ProjectExplorer/Cards/GradientAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointBreakAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointLimitAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointMotorAssetCard.h"
#include "Windows/ProjectExplorer/Cards/NodeAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Number/ConstantNumberAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Number/TimeNumberAssetCard.h"
#include "Windows/ProjectExplorer/Cards/ProgressAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/AnimationAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/ColorTableAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/CollisionShapeAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/MaterialAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/FaceValuesAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/RigidBodyAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/SoftBodyAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/TextureResourceAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/TriangulationSkinningAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/UVAssetCard.h"
#include "Windows/ProjectExplorer/Cards/SkeletonAssetCard.h"
#include "Windows/ProjectExplorer/Cards/TextNoteAssetCard.h"
#include "Windows/ProjectExplorer/Cards/TextureAssetCard.h"
#include "Windows/ProjectExplorer/Cards/VectorGraphicsAssetCard.h"

#include <stdexcept>

AssetCardFactory::AssetCardFactory()
{
    registerCard("AnimationResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<AnimationAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("BoxRegion",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<BoxRegionAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Cad",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) { return std::make_unique<CadAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("ColorGradient",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<ColorGradientAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("ColorTableResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<ColorTableAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("CollisionShapeResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<CollisionShapeAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("ConstantNumber",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<ConstantNumberAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Curve",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) { return std::make_unique<CurveAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("FaceValuesResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<FaceValuesAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Gradient",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<GradientAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Joint",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) { return std::make_unique<JointAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("JointBreakResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<JointBreakAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("JointLimitResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<JointLimitAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("JointMotorResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<JointMotorAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("MaterialResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<MaterialAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Node",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) { return std::make_unique<NodeAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Progress",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<ProgressAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("RigidBodyResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<RigidBodyAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Sdf",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) { return std::make_unique<SdfAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("CurveSdf",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<CurveSdfAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Skeleton",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<SkeletonAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("SoftBodyResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<SoftBodyAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("SplitCurve",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<SplitCurveAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("TextNote",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<TextNoteAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Texture",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) { return std::make_unique<TextureAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("TextureResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<TextureResourceAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("TimeNumber",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<TimeNumberAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Triangulation",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<TriangulationAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("TriangulationSkinningResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<TriangulationSkinningAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("UVResource",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) { return std::make_unique<UVAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("VectorGraphics",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<VectorGraphicsAssetCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Voxel1Bit",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<VoxelAsset1BitCard>(assetGuid, gatedDatabase, snapshot); });
    registerCard("Voxel8Bit",
                 [](const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                 { return std::make_unique<VoxelAsset8BitCard>(assetGuid, gatedDatabase, snapshot); });
}

AssetCardFactory::~AssetCardFactory() {}

void AssetCardFactory::registerCard(const std::string& assetType, std::function<std::unique_ptr<AssetCard>(const CADacomb::GUID&, GatedDatabase&, const ProjectSnapshot&)> creator)
{
    creators[assetType] = std::move(creator);
}

std::unique_ptr<AssetCard> AssetCardFactory::getCard(const std::string& assetType, const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) const
{
    std::unordered_map<std::string, std::function<std::unique_ptr<AssetCard>(const CADacomb::GUID&, GatedDatabase&, const ProjectSnapshot&)>>::const_iterator creatorIt = creators.find(assetType);
    if (creatorIt != creators.end() && creatorIt->second)
    {
        std::unique_ptr<AssetCard> created = creatorIt->second(assetGuid, gatedDatabase, snapshot);
        if (created)
        {
            return created;
        }
    }

    throw std::runtime_error("No AssetCard registered for asset type: " + assetType);
}
