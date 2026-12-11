#include "Windows/ProjectExplorer/Cards/AssetCardFactory.h"

#include "Windows/ProjectExplorer/Cards/Geometry/CadAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/CurveAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/SdfAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/TriangulationAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Geometry/VoxelAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointBreakAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointLimitAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointMotorAssetCard.h"
#include "Windows/ProjectExplorer/Cards/NodeAssetCard.h"
#include "Windows/ProjectExplorer/Cards/ProgressAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Resource/AnimationAssetCard.h"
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
    registerCard("AnimationResource", [](const CADacomb::GUID& assetGuid) { return std::make_unique<AnimationAssetCard>(assetGuid); });
    registerCard("Cad", [](const CADacomb::GUID& assetGuid) { return std::make_unique<CadAssetCard>(assetGuid); });
    registerCard("Curve", [](const CADacomb::GUID& assetGuid) { return std::make_unique<CurveAssetCard>(assetGuid); });
    registerCard("FaceValuesResource", [](const CADacomb::GUID& assetGuid) { return std::make_unique<FaceValuesAssetCard>(assetGuid); });
    registerCard("Joint", [](const CADacomb::GUID& assetGuid) { return std::make_unique<JointAssetCard>(assetGuid); });
    registerCard("JointBreakResource", [](const CADacomb::GUID& assetGuid) { return std::make_unique<JointBreakAssetCard>(assetGuid); });
    registerCard("JointLimitResource", [](const CADacomb::GUID& assetGuid) { return std::make_unique<JointLimitAssetCard>(assetGuid); });
    registerCard("JointMotorResource", [](const CADacomb::GUID& assetGuid) { return std::make_unique<JointMotorAssetCard>(assetGuid); });
    registerCard("Node", [](const CADacomb::GUID& assetGuid) { return std::make_unique<NodeAssetCard>(assetGuid); });
    registerCard("Progress", [](const CADacomb::GUID& assetGuid) { return std::make_unique<ProgressAssetCard>(assetGuid); });
    registerCard("RigidBodyResource", [](const CADacomb::GUID& assetGuid) { return std::make_unique<RigidBodyAssetCard>(assetGuid); });
    registerCard("Sdf", [](const CADacomb::GUID& assetGuid) { return std::make_unique<SdfAssetCard>(assetGuid); });
    registerCard("Skeleton", [](const CADacomb::GUID& assetGuid) { return std::make_unique<SkeletonAssetCard>(assetGuid); });
    registerCard("SoftBodyResource", [](const CADacomb::GUID& assetGuid) { return std::make_unique<SoftBodyAssetCard>(assetGuid); });
    registerCard("TextNote", [](const CADacomb::GUID& assetGuid) { return std::make_unique<TextNoteAssetCard>(assetGuid); });
    registerCard("Texture", [](const CADacomb::GUID& assetGuid) { return std::make_unique<TextureAssetCard>(assetGuid); });
    registerCard("TextureResource", [](const CADacomb::GUID& assetGuid) { return std::make_unique<TextureResourceAssetCard>(assetGuid); });
    registerCard("Triangulation", [](const CADacomb::GUID& assetGuid) { return std::make_unique<TriangulationAssetCard>(assetGuid); });
    registerCard("TriangulationSkinningResource", [](const CADacomb::GUID& assetGuid) { return std::make_unique<TriangulationSkinningAssetCard>(assetGuid); });
    registerCard("UVResource", [](const CADacomb::GUID& assetGuid) { return std::make_unique<UVAssetCard>(assetGuid); });
    registerCard("VectorGraphics", [](const CADacomb::GUID& assetGuid) { return std::make_unique<VectorGraphicsAssetCard>(assetGuid); });
    registerCard("Voxel", [](const CADacomb::GUID& assetGuid) { return std::make_unique<VoxelAssetCard>(assetGuid); });
}

AssetCardFactory::~AssetCardFactory() {}

void AssetCardFactory::registerCard(const std::string& assetType, std::function<std::unique_ptr<AssetCard>(const CADacomb::GUID&)> creator)
{
    creators[assetType] = std::move(creator);
}

std::unique_ptr<AssetCard> AssetCardFactory::getCard(const std::string& assetType, const CADacomb::GUID& assetGuid) const
{
    std::unordered_map<std::string, std::function<std::unique_ptr<AssetCard>(const CADacomb::GUID&)>>::const_iterator creatorIt = creators.find(assetType);
    if (creatorIt != creators.end() && creatorIt->second)
    {
        std::unique_ptr<AssetCard> created = creatorIt->second(assetGuid);
        if (created)
        {
            return created;
        }
    }

    throw std::runtime_error("No AssetCard registered for asset type: " + assetType);
}
