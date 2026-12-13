#include "UI/ContextMenu/AssetContextMenuFactory.h"

#include "UI/ContextMenu/Asset/CadAssetContextMenu.h"
#include "UI/ContextMenu/Asset/JointAssetContextMenu.h"
#include "UI/ContextMenu/Asset/SdfAssetContextMenu.h"
#include "UI/ContextMenu/Asset/TextureAssetContextMenu.h"
#include "UI/ContextMenu/Asset/TriangulationAssetContextMenu.h"
#include "UI/ContextMenu/Asset/VectorGraphicsAssetContextMenu.h"
#include "UI/ContextMenu/Asset/VoxelAsset1BitContextMenu.h"
#include "UI/ContextMenu/Asset/VoxelAsset8BitContextMenu.h"

AssetContextMenuFactory::AssetContextMenuFactory()
{
    registerMenus();
}

AssetContextMenuFactory::~AssetContextMenuFactory() {}

std::unique_ptr<AssetContextMenu> AssetContextMenuFactory::create(const std::string& assetType) const
{
    auto it = creators.find(assetType);
    if (it != creators.end() && it->second)
    {
        return it->second();
    }

    return nullptr;
}

void AssetContextMenuFactory::registerMenu(const std::string& assetType, std::function<std::unique_ptr<AssetContextMenu>()> creator)
{
    creators[assetType] = std::move(creator);
}

void AssetContextMenuFactory::registerMenus()
{
    registerMenu("Cad", []() { return std::make_unique<CadAssetContextMenu>(); });
    registerMenu("Joint", []() { return std::make_unique<JointAssetContextMenu>(); });
    registerMenu("Sdf", []() { return std::make_unique<SdfAssetContextMenu>(); });
    registerMenu("Texture", []() { return std::make_unique<TextureAssetContextMenu>(); });
    registerMenu("Triangulation", []() { return std::make_unique<TriangulationAssetContextMenu>(); });
    registerMenu("VectorGraphics", []() { return std::make_unique<VectorGraphicsAssetContextMenu>(); });
    registerMenu("Voxel1Bit", []() { return std::make_unique<VoxelAsset1BitContextMenu>(); });
    registerMenu("Voxel8Bit", []() { return std::make_unique<VoxelAsset8BitContextMenu>(); });
}
