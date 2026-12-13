#include "Commands/IO/LoadAssetCommand.h"

#include "Database/Asset.h"
#include "Database/Asset/Resource/AnimationResource.h"
#include "Database/Asset/Resource/ColorTableResource.h"
#include "Database/Asset/Resource/TextureResource.h"
#include "Database/Asset/Resource/TriangulationSkinningResource.h"
#include "Database/Asset/Resource/UVResource.h"
#include "Database/Asset/SkeletonAsset.h"
#include "Database/Database.h"
#include "IO/AssetLoader/AssetLoader.h"
#include "IO/AssetLoader/AssetLoaderFactory.h"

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
           "Purpose: Loads a CAD (STEP), Triangulation (STL), or Voxel (SVO) asset from a source callback or file path into the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"LoadAsset\",\n"
           "  \"version\": 1,\n"
           "  \"name\": \"<string>\",\n"
           "  \"assetType\": \"Cad\" | \"Triangulation\" | \"Voxel\" (optional if inferrable from file extension),\n"
           "  \"source\": <callback or string>\n"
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
    name   = node["name"].asString();
    source = node["source"];
    if (node.contains("assetType") && node["assetType"].isString())
    {
        assetType = node["assetType"].asString();
    }
    else
    {
        assetType.clear();
    }
}

Polyglot::Node LoadAssetCommand::execute(Database& database)
{
    AssetLoaderFactory factory;
    std::string        resolvedType = factory.resolveAssetType(assetType, source, name);
    auto               loader       = factory.create(resolvedType);
    if (!loader)
    {
        return createErrorResponse("UnsupportedType", "Unsupported asset type: " + resolvedType);
    }

    std::vector<std::shared_ptr<Asset>> loadedBundle = loader->loadBundle(name, source);
    if (loadedBundle.empty() || !loadedBundle.front())
    {
        return createErrorResponse("LoadFailed", "Failed to load asset: " + name);
    }

    createdAssets                  = std::move(loadedBundle);
    std::shared_ptr<Asset> primary = createdAssets.front();

    for (const std::shared_ptr<Asset>& asset : createdAssets)
    {
        database.getProject().addAsset(asset);
    }

    linkBundle(database);

    return createResponse({
      { "assetGuid", primary->getId().toString() },
      { "assetType",          primary->getType() },
      {      "name",                        name }
    });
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

    Project&                            project = database.getProject();
    std::shared_ptr<Asset>              primary = createdAssets.front();
    std::shared_ptr<Asset>              skinningAsset;
    std::shared_ptr<Asset>              skeletonAsset;
    std::vector<std::shared_ptr<Asset>> animationAssets;

    for (size_t i = 1; i < createdAssets.size(); i++)
    {
        const std::shared_ptr<Asset>& asset = createdAssets[i];
        if (std::dynamic_pointer_cast<TextureResource>(asset))
        {
            project.linkResource(primary->getId(), asset->getId(), "Texture");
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
            project.linkResource(primary->getId(), asset->getId(), "ColorTable");
        }
        else if (std::dynamic_pointer_cast<AnimationResource>(asset))
        {
            animationAssets.push_back(asset);
        }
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
      {      "name",          "Mesh" },
      { "assetType", "Triangulation" },
      {    "source",      "mesh.stl" }
    }));
    CHECK(cmd.getType() == "LoadAsset");
    CHECK(cmd.getVersion() == 1);
    CHECK_FALSE(cmd.getDescription().empty());
    Database db;
    CHECK(cmd.getRequiredAssets(db).empty());
}
#endif
