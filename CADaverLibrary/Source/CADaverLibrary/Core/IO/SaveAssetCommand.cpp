#include "Core/IO/SaveAssetCommand.h"

#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Core/IO/AssetExporter.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/SdfAsset.h"
#include "Resources/Texture/TextureResource.h"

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
    std::string error;
    if (!AssetExporter::save(database.getProject(), database.getCurrentTime(), assetGuid, destination, error))
    {
        return createErrorResponse("SaveFailed", error);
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
