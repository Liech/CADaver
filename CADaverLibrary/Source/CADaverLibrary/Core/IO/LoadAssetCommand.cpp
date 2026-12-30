#include "Core/IO/LoadAssetCommand.h"

#include "Animation/AnimationResource.h"
#include "Animation/SkeletonAsset.h"
#include "Animation/Skinning/TriangulationSkinningResource.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Core/IO/AssetLoader.h"
#include "Core/IO/AssetLoaderFactory.h"
#include "Geometry/Sdf/CurveSdfResource.h"
#include "Geometry/Sdf/SdfResource.h"
#include "Geometry/Triangulation/Attributes/UVResource.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Geometry/Voxel/Voxel8BitResource.h"
#include "Region/BoxRegionAsset.h"
#include "Region/Rect/RectRegionAsset.h"
#include "Resources/ColorTable/ColorTableResource.h"
#include "Resources/Texture/TextureResource.h"
#include "Resources/VectorGraphics/VectorGraphicsResource.h"
#include <stdexcept>

LoadAssetCommand::LoadAssetCommand() {}

LoadAssetCommand::~LoadAssetCommand() {}

std::string LoadAssetCommand::getType() const
{
    return "LoadAsset";
}

int LoadAssetCommand::getVersion() const
{
    return 1;
}

std::string LoadAssetCommand::getDescription() const
{
    return "Command: LoadAsset\n"
           "Version: 1\n"
           "Purpose: Loads a CAD (STEP), Triangulation (STL), or Voxel (SVO) asset from binary bytes into the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"LoadAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": \"<string>\",\n"
           "  \"name\": \"<string>\",\n"
           "  \"assetType\": \"Cad\" | \"Triangulation\" | \"Voxel1Bit\" | \"Voxel8Bit\" | \"Vox\" | \"Image\" | \"Svg\",\n"
           "  \"source\": <binary bytes>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"LoadAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": \"<string>\",\n"
           "  \"assetType\": \"<string>\",\n"
           "  \"name\": \"<string>\"\n"
           "}";
}

void LoadAssetCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    name      = node["name"].asString();
    source    = Polyglot::Node(node["source"].asBinary());
    assetType = node["assetType"].asString();
}

void LoadAssetCommand::execute(Database& database)
{
    AssetLoaderFactory factory;
    std::string        resolvedType = factory.resolveAssetType(assetType, source, name);
    auto               loader       = factory.create(resolvedType);
    if (!loader)
    {
        throw std::runtime_error(std::string("UnsupportedType") + ": " + ("Unsupported asset type: " + resolvedType));
    }

    std::vector<std::shared_ptr<Asset>> loadedBundle = loader->loadBundle(name, source);
    if (loadedBundle.empty() || !loadedBundle.front())
    {
        throw std::runtime_error(std::string("LoadFailed") + ": " + ("Failed to load asset: " + name));
    }

    createdAssets                  = std::move(loadedBundle);
    std::shared_ptr<Asset> primary = createdAssets.front();
    primary->setId(assetGuid);

    for (const std::shared_ptr<Asset>& asset : createdAssets)
    {
        database.getProject().addAsset(asset);
    }

    linkBundle(database);

    return;
}

bool LoadAssetCommand::isUndoable() const
{
    return !createdAssets.empty();
}

void LoadAssetCommand::undo(Database& database)
{
    for (const std::shared_ptr<Asset>& asset : createdAssets)
    {
        database.getProject().removeAsset(asset->getId());
    }
}

void LoadAssetCommand::redo(Database& database)
{
    if (createdAssets.empty())
    {
        return;
    }

    for (const std::shared_ptr<Asset>& asset : createdAssets)
    {
        database.getProject().addAsset(asset);
    }

    linkBundle(database);
}

void LoadAssetCommand::linkBundle(Database& database) const
{
    if (createdAssets.size() <= 1)
    {
        return;
    }

    Project&                            project             = database.getProject();
    std::shared_ptr<Asset>              primary             = createdAssets.front();
    bool                                primaryIsRectRegion = std::dynamic_pointer_cast<RectRegionAsset>(primary) != nullptr;
    std::shared_ptr<Asset>              skinningAsset;
    std::shared_ptr<Asset>              skeletonAsset;
    std::shared_ptr<Asset>              voxel8BitAsset;
    std::shared_ptr<Asset>              colorTableAsset;
    std::vector<std::shared_ptr<Asset>> animationAssets;

    for (size_t i = 1; i < createdAssets.size(); i++)
    {
        const std::shared_ptr<Asset>& asset = createdAssets[i];
        if (std::dynamic_pointer_cast<TextureResource>(asset))
        {
            project.linkResource(primary->getId(), asset->getId(), primaryIsRectRegion ? "Planar" : "Texture");
        }
        else if (std::dynamic_pointer_cast<VectorGraphicsResource>(asset))
        {
            project.linkResource(primary->getId(), asset->getId(), "Planar");
        }
        else if (std::dynamic_pointer_cast<Voxel1BitResource>(asset))
        {
            project.linkResource(primary->getId(), asset->getId(), "Volume");
        }
        else if (std::dynamic_pointer_cast<Voxel8BitResource>(asset))
        {
            project.linkResource(primary->getId(), asset->getId(), "Volume");
            voxel8BitAsset = asset;
        }
        else if (std::dynamic_pointer_cast<SdfResource>(asset) || std::dynamic_pointer_cast<CurveSdfResource>(asset))
        {
            project.linkResource(primary->getId(), asset->getId(), "Volume");
        }
        else if (std::dynamic_pointer_cast<UVResource>(asset))
        {
            project.linkResource(primary->getId(), asset->getId(), "UV");
        }
        else if (std::dynamic_pointer_cast<TriangulationSkinningResource>(asset))
        {
            project.linkResource(primary->getId(), asset->getId(), "Skinning");
            skinningAsset = asset;
        }
        else if (std::dynamic_pointer_cast<SkeletonAsset>(asset))
        {
            skeletonAsset = asset;
        }
        else if (std::dynamic_pointer_cast<ColorTableResource>(asset))
        {
            colorTableAsset = asset;
        }
        else if (std::dynamic_pointer_cast<AnimationResource>(asset))
        {
            animationAssets.push_back(asset);
        }
    }

    if (colorTableAsset)
    {
        CADacomb::GUID colorTableHostId = voxel8BitAsset ? voxel8BitAsset->getId() : primary->getId();
        project.linkResource(colorTableHostId, colorTableAsset->getId(), "ColorTable");
    }

    if (skinningAsset && skeletonAsset)
    {
        project.linkResource(skinningAsset->getId(), skeletonAsset->getId(), "Skeleton");
    }

    if (skeletonAsset)
    {
        for (const std::shared_ptr<Asset>& animationAsset : animationAssets)
        {
            project.linkResource(skeletonAsset->getId(), animationAsset->getId(), "Animation");
        }
    }
}

size_t LoadAssetCommand::getUndoSize() const
{
    size_t total = sizeof(LoadAssetCommand);
    for (const std::shared_ptr<Asset>& asset : createdAssets)
    {
        total += asset->getSizeInBytes();
    }
    return total;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("LoadAssetCommand/TypeAndVersion")
{
    LoadAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", CADacomb::GUID::random().toString() },
      {      "name",                              "Mesh" },
      { "assetType",                     "Triangulation" },
      {    "source",              std::vector<uint8_t>{} }
    }));
    CHECK(cmd.getType() == "LoadAsset");
    CHECK(cmd.getVersion() == 1);
    CHECK_FALSE(cmd.getDescription().empty());
    Database db;
    CHECK(cmd.getRequiredAssets(db).empty());
}
#endif
