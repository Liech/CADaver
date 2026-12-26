#include "Workspace/Project/GetAssetInfoCommand.h"

#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Core/Snapshot/AssetDetailsCollector.h"
#include "Core/Snapshot/AssetDetailsFactory.h"

#include <memory>

GetAssetInfoCommand::GetAssetInfoCommand() {}

GetAssetInfoCommand::~GetAssetInfoCommand() {}

std::string GetAssetInfoCommand::getType() const
{
    return "GetAssetInfo";
}

int GetAssetInfoCommand::getVersion() const
{
    return 1;
}

std::string GetAssetInfoCommand::getDescription() const
{
    return "Command: GetAssetInfo\n"
           "Version: 1\n"
           "Purpose: Queries detailed metadata for a specific asset by GUID.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetAssetInfo\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetAssetInfo\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"assetName\": <string>,\n"
           "  \"assetType\": <string>,\n"
           "  \"sizeInBytes\": <size_t>,\n"
           "  \"revision\": <size_t>\n"
           "}";
}

bool GetAssetInfoCommand::isReadOnly() const
{
    return true;
}

void GetAssetInfoCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
}

Polyglot::Node GetAssetInfoCommand::execute(Database& database)
{
    std::shared_ptr<Asset> foundAsset = database.getProject().getAsset(assetGuid);
    if (!foundAsset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found");
    }

    Polyglot::Node response = createResponse({
      {   "assetGuid", foundAsset->getId().toString() },
      {   "assetName",          foundAsset->getName() },
      {   "assetType",          foundAsset->getType() },
      { "sizeInBytes",   foundAsset->getSizeInBytes() },
      {    "revision",      foundAsset->getRevision() },
      {   "dimension",       static_cast<uint32_t>(0) }
    });

    std::unique_ptr<AssetDetailsCollector> collector = AssetDetailsFactory::getInstance().create(foundAsset->getType());
    if (collector)
    {
        collector->populate(*foundAsset, database, response);
    }

    return response;
}

#ifdef ISTESTPROJECT
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetAssetInfoCommand/NotFound")
{
    Database            database;
    GetAssetInfoCommand cmd;
    cmd.setInput({
      {      "type",                      "GetAssetInfo" },
      {   "version",                                   1 },
      { "assetGuid", CADacomb::GUID::random().toString() }
    });

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "Error");
    CHECK(result.at("command") == "GetAssetInfo");
    CHECK(result.at("errorType") == "AssetNotFound");
}

TEST_CASE("GetAssetInfoCommand/FindByGuid")
{
    Database database;
    auto     asset = std::make_shared<VoxelAsset1Bit>();
    asset->setName("VoxelModel");
    asset->setSVO(std::make_unique<CADacomb::SVO<bool>>(16, false));
    database.getProject().addAsset(asset);

    GetAssetInfoCommand cmd;
    cmd.setInput({
      {      "type",            "GetAssetInfo" },
      {   "version",                         1 },
      { "assetGuid", asset->getId().toString() }
    });

    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type") == "GetAssetInfo");
    CHECK(result.at("assetGuid") == asset->getId().toString());
    CHECK(result.at("assetName") == "VoxelModel");
    CHECK(result.at("assetType") == "Voxel1Bit");
    CHECK(result.at("sizeInBytes") == asset->getSizeInBytes());
    CHECK(result.at("revision") == asset->getRevision());
    CHECK(result.at("dimension") == 16);
}

#endif
