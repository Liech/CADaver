#include "Core/IO/SaveAssetCommand.h"

#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Core/IO/AssetSaver.h"
#include "Core/IO/AssetSaverFactory.h"
#include "Core/Utility/IOValueGrabber.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/SdfAsset.h"
#include "Geometry/Sdf/SdfAssetSaver.h"
#include "Geometry/Voxel/VoxAssetSaver.h"
#include "Resources/ColorTable/ColorTableResource.h"
#include "Resources/Texture/TextureResource.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

SaveAssetCommand::SaveAssetCommand() {}

SaveAssetCommand::~SaveAssetCommand() {}

std::string SaveAssetCommand::getType() const
{
    return "SaveAsset";
}

int SaveAssetCommand::getVersion() const
{
    return 1;
}

std::string SaveAssetCommand::getDescription() const
{
    return "Command: SaveAsset\n"
           "Version: 1\n"
           "Purpose: Saves any supported project asset (Cad, Triangulation, Voxel) to a destination callback or file path.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SaveAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"destination\": <callback or string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SaveAsset\",\n"
           "  \"version\": 1\n"
           "}";
}

bool SaveAssetCommand::isReadOnly() const
{
    return true;
}

std::vector<AssetAccessRequest> SaveAssetCommand::getRequiredAssets(const Database& database) const
{
    std::vector<AssetAccessRequest> required = { AssetAccessRequest(assetGuid, AssetAccessMode::SharedRead) };
    auto                            asset    = database.getProject().getAsset(assetGuid);
    if (!asset)
    {
        return required;
    }

    if (asset->getType() == "Texture")
    {
        auto linkedTexture = database.getProject().getLinkedTexture(assetGuid);
        if (linkedTexture)
        {
            required.emplace_back(linkedTexture->getId(), AssetAccessMode::SharedRead);
        }
    }
    else if (asset->getType() == "Voxel8Bit")
    {
        auto linkedTable = database.getProject().getLinkedAsset(assetGuid, "ColorTable");
        if (linkedTable)
        {
            required.emplace_back(linkedTable->getId(), AssetAccessMode::SharedRead);
        }
    }
    else if (asset->getType() == "Sdf")
    {
        auto sdfAsset = std::dynamic_pointer_cast<const SdfAsset>(asset);
        if (sdfAsset)
        {
            std::vector<CADacomb::GUID> linked = sdfAsset->getLinkedInputAssetIds(database.getProject());
            for (const CADacomb::GUID& linkedId : linked)
            {
                required.emplace_back(linkedId, AssetAccessMode::SharedRead);
            }
        }
    }
    else if (asset->getType() == "CurveSdf")
    {
        auto curveSdfAsset = std::dynamic_pointer_cast<const CurveSdfAsset>(asset);
        if (curveSdfAsset)
        {
            std::vector<CADacomb::GUID> linked = curveSdfAsset->getLinkedInputAssetIds(database.getProject());
            for (const CADacomb::GUID& linkedId : linked)
            {
                required.emplace_back(linkedId, AssetAccessMode::SharedRead);
            }
        }
    }

    return required;
}

void SaveAssetCommand::setInput(const Polyglot::Node& node)
{
    assetGuid   = node["assetGuid"].asString();
    destination = node["destination"];
}

Polyglot::Node SaveAssetCommand::execute(Database& database)
{
    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    std::shared_ptr<const Asset> assetToSave = baseAsset;
    if (baseAsset->getType() == "Texture")
    {
        assetToSave = database.getProject().getLinkedTexture(assetGuid);
        if (!assetToSave)
        {
            return createErrorResponse("TextureNotLinked", "TextureAsset has no linked TextureResource: " + assetGuid.toString());
        }
    }

    if (assetToSave->getType() == "Sdf" || assetToSave->getType() == "CurveSdf")
    {
        SdfAsset resolvedAsset;
        resolvedAsset.setName(assetToSave->getName());
        if (auto sdfAsset = std::dynamic_pointer_cast<const SdfAsset>(assetToSave))
        {
            resolvedAsset.setSdf(sdfAsset->resolveSdf(database.getProject(), database.getCurrentTime()));
        }
        else if (auto curveSdfAsset = std::dynamic_pointer_cast<const CurveSdfAsset>(assetToSave))
        {
            resolvedAsset.setSdf(curveSdfAsset->resolveSdf(database.getProject(), database.getCurrentTime()));
        }
        SdfAssetSaver sdfSaver;
        if (!sdfSaver.save(resolvedAsset, destination))
        {
            return createErrorResponse("WriteFailed", "Failed to save SDF asset: " + baseAsset->getName());
        }
        return createResponse();
    }

    if (assetToSave->getType() == "Voxel8Bit" && IOValueGrabber::isFilePath(destination))
    {
        std::string ext = std::filesystem::path(IOValueGrabber::grabFilePath(destination)).extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (ext == ".vox")
        {
            auto                                linkedTable = std::dynamic_pointer_cast<const ColorTableResource>(database.getProject().getLinkedAsset(assetGuid, "ColorTable"));
            CADacomb::Interpolation::ColorTable palette     = linkedTable ? linkedTable->getColorTable() : CADacomb::Interpolation::ColorTable();
            VoxAssetSaver                       voxSaver(palette);
            if (!voxSaver.save(*assetToSave, destination))
            {
                return createErrorResponse("WriteFailed", "Failed to save VOX asset: " + baseAsset->getName());
            }
            return createResponse();
        }
    }

    AssetSaverFactory factory;
    auto              saver = factory.create(assetToSave->getType());
    if (!saver)
    {
        return createErrorResponse("UnsupportedType", "Unsupported asset type: " + assetToSave->getType());
    }

    if (!saver->save(*assetToSave, destination))
    {
        return createErrorResponse("WriteFailed", "Failed to save asset: " + baseAsset->getName());
    }

    return createResponse();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SaveAssetCommand/TypeAndVersion")
{
    CADacomb::GUID   guid = CADacomb::GUID::random();
    SaveAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      {   "assetGuid", guid.toString() },
      { "destination",    "output.stl" }
    }));
    CHECK(cmd.getType() == "SaveAsset");
    CHECK(cmd.getVersion() == 1);
    CHECK_FALSE(cmd.getDescription().empty());
    Database db;
    REQUIRE(cmd.getRequiredAssets(db).size() == 1);
    CHECK(cmd.getRequiredAssets(db).front().getAssetGuid() == guid);
}
#endif
