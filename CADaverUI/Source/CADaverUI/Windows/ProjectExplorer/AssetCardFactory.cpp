#include "Windows/ProjectExplorer/AssetCardFactory.h"

#include "Windows/ProjectExplorer/Cards/CadAssetCard.h"
#include "Windows/ProjectExplorer/Cards/FaceValuesAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointBreakAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointLimitAssetCard.h"
#include "Windows/ProjectExplorer/Cards/Joint/JointMotorAssetCard.h"
#include "Windows/ProjectExplorer/Cards/RigidBodyAssetCard.h"
#include "Windows/ProjectExplorer/Cards/SaveableAssetCard.h"
#include "Windows/ProjectExplorer/Cards/SdfAssetCard.h"
#include "Windows/ProjectExplorer/Cards/SoftBodyAssetCard.h"
#include "Windows/ProjectExplorer/Cards/TextNoteAssetCard.h"
#include "Windows/ProjectExplorer/Cards/TriangulationAssetCard.h"
#include "Windows/ProjectExplorer/Cards/VoxelAssetCard.h"
#include "Windows/ProjectExplorer/ProgressAssetCard.h"

AssetCardFactory::AssetCardFactory()
{
    registerCard("Cad", []() { return std::make_unique<CadAssetCard>(); });
    registerCard("FaceValuesResource", []() { return std::make_unique<FaceValuesAssetCard>(); });
    registerCard("Joint", []() { return std::make_unique<JointAssetCard>(); });
    registerCard("JointBreakResource", []() { return std::make_unique<JointBreakAssetCard>(); });
    registerCard("JointLimitResource", []() { return std::make_unique<JointLimitAssetCard>(); });
    registerCard("JointMotorResource", []() { return std::make_unique<JointMotorAssetCard>(); });
    registerCard("Progress", []() { return std::make_unique<ProgressAssetCard>(); });
    registerCard("RigidBodyResource", []() { return std::make_unique<RigidBodyAssetCard>(); });
    registerCard("Sdf", []() { return std::make_unique<SdfAssetCard>(); });
    registerCard("SoftBodyResource", []() { return std::make_unique<SoftBodyAssetCard>(); });
    registerCard("TextNote", []() { return std::make_unique<TextNoteAssetCard>(); });
    registerCard("Texture", []() { return std::make_unique<SaveableAssetCard>(); });
    registerCard("TextureResource", []() { return std::make_unique<SaveableAssetCard>(); });
    registerCard("Triangulation", []() { return std::make_unique<TriangulationAssetCard>(); });
    registerCard("VectorGraphics", []() { return std::make_unique<SaveableAssetCard>(); });
    registerCard("Voxel", []() { return std::make_unique<VoxelAssetCard>(); });
}

AssetCardFactory::~AssetCardFactory() {}

void AssetCardFactory::registerCard(const std::string& assetType, std::function<std::unique_ptr<AssetCard>()> creator)
{
    creators[assetType] = std::move(creator);
    instances.erase(assetType);
}

const AssetCard& AssetCardFactory::getCard(const std::string& assetType)
{
    std::unordered_map<std::string, std::unique_ptr<AssetCard>>::const_iterator instIt = instances.find(assetType);
    if (instIt != instances.end())
    {
        return *instIt->second;
    }

    std::unordered_map<std::string, std::function<std::unique_ptr<AssetCard>()>>::const_iterator creatorIt = creators.find(assetType);
    if (creatorIt != creators.end() && creatorIt->second)
    {
        std::unique_ptr<AssetCard> created = creatorIt->second();
        if (created)
        {
            const AssetCard& ref = *created;
            instances[assetType] = std::move(created);
            return ref;
        }
    }

    return defaultCard;
}
