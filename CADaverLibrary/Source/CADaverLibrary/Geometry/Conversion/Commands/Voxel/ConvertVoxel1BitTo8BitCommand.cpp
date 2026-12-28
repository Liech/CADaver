#include "Geometry/Conversion/Commands/Voxel/ConvertVoxel1BitTo8BitCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"

#include <algorithm>

ConvertVoxel1BitTo8BitCommand::ConvertVoxel1BitTo8BitCommand() {}

ConvertVoxel1BitTo8BitCommand::~ConvertVoxel1BitTo8BitCommand() {}

std::string ConvertVoxel1BitTo8BitCommand::getType() const
{
    return "ConvertVoxel1BitTo8Bit";
}

int ConvertVoxel1BitTo8BitCommand::getVersion() const
{
    return 1;
}

std::string ConvertVoxel1BitTo8BitCommand::getDescription() const
{
    return "Command: ConvertVoxel1BitTo8Bit\n"
           "Version: 1\n"
           "Purpose: Converts a 1-bit binary VoxelAsset1Bit into an 8-bit indexed VoxelAsset8Bit.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertVoxel1BitTo8Bit\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"fillIndex\": <integer (optional, 1..255, default: 1)>,\n"
           "  \"deleteOrigin\": <boolean (optional, default: false)>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertVoxel1BitTo8Bit\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"assetType\": \"Voxel8Bit\",\n"
           "  \"name\": <string>\n"
           "}";
}

bool ConvertVoxel1BitTo8BitCommand::isReadOnly() const
{
    return false;
}

std::vector<AssetAccessRequest> ConvertVoxel1BitTo8BitCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, deleteOrigin ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SharedRead) };
}

void ConvertVoxel1BitTo8BitCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    fillIndex       = static_cast<uint8_t>(std::clamp(node["fillIndex"].asInt(), 1, 255));
    deleteOrigin    = node["deleteOrigin"].asBool();
}

Polyglot::Node ConvertVoxel1BitTo8BitCommand::execute(Database& database)
{
    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto voxelAsset = std::dynamic_pointer_cast<VoxelAsset1Bit>(baseAsset);
    if (!voxelAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a VoxelAsset1Bit: " + assetGuid.toString());
    }

    auto resultAsset = AssetConverter::voxel1BitTo8Bit(*voxelAsset, fillIndex);
    if (!resultAsset)
    {
        return createErrorResponse("ConversionFailed", "Failed to convert VoxelAsset1Bit to VoxelAsset8Bit: " + voxelAsset->getName());
    }

    resultAsset->setId(resultAssetGuid);
    assetTransformation = voxelAsset->getWorldTransform();
    createdAsset        = resultAsset;
    originAsset         = voxelAsset;

    database.getProject().addAsset(resultAsset);
    database.getProject().setAssetTransformation(resultAsset->getId(), assetTransformation);
    if (deleteOrigin)
    {
        database.getProject().removeAsset(originAsset->getId());
    }

    return createResponse({
      { "assetGuid", resultAsset->getId().toString() },
      { "assetType",          resultAsset->getType() },
      {      "name",          resultAsset->getName() }
    });
}

bool ConvertVoxel1BitTo8BitCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertVoxel1BitTo8BitCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
    if (deleteOrigin && originAsset)
    {
        database.getProject().addAsset(originAsset);
        database.getProject().setAssetTransformation(originAsset->getId(), assetTransformation);
    }
}

void ConvertVoxel1BitTo8BitCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        database.getProject().setAssetTransformation(createdAsset->getId(), assetTransformation);
    }
    if (deleteOrigin && originAsset)
    {
        database.getProject().removeAsset(originAsset->getId());
    }
}

size_t ConvertVoxel1BitTo8BitCommand::getUndoSize() const
{
    size_t total = sizeof(ConvertVoxel1BitTo8BitCommand);
    if (createdAsset)
    {
        total += createdAsset->getSizeInBytes();
    }
    if (deleteOrigin && originAsset)
    {
        total += originAsset->getSizeInBytes();
    }
    return total;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertVoxel1BitTo8BitCommand/ConvertsAndSupportsUndoRedo")
{
    Database database;
    auto     voxel1 = std::make_shared<VoxelAsset1Bit>();
    voxel1->setName("BinaryCube");
    auto svo = std::make_unique<CADacomb::SVO<bool>>(4u, false);
    svo->setVoxel(glm::ivec3(1, 2, 3), true);
    voxel1->setSVO(std::move(svo));
    voxel1->setAABB(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(4.0)));
    database.getProject().addAsset(voxel1);

    ConvertVoxel1BitTo8BitCommand cmd;
    cmd.setInput(Polyglot::Node({
      {       "assetGuid",          voxel1->getId().toString() },
      { "resultAssetGuid", CADacomb::GUID::random().toString() },
      {       "fillIndex",                                   7 },
      {    "deleteOrigin",                               false }
    }));

    Polyglot::Node res = cmd.execute(database);
    REQUIRE(res["type"].asString() == "ConvertVoxel1BitTo8Bit");
    CHECK(res["assetType"].asString() == "Voxel8Bit");

    CADacomb::GUID createdGuid(res["assetGuid"].asString());
    auto           created = std::dynamic_pointer_cast<VoxelAsset8Bit>(database.getProject().getAsset(createdGuid));
    REQUIRE(created != nullptr);
    CHECK(created->getDimension() == 4u);
    CHECK(created->getSVO().getVoxel(glm::ivec3(1, 2, 3)) == 7u);
    CHECK(created->getSVO().getVoxel(glm::ivec3(0, 0, 0)) == 0u);

    cmd.undo(database);
    CHECK(database.getProject().getAsset(createdGuid) == nullptr);
    cmd.redo(database);
    CHECK(database.getProject().getAsset(createdGuid) != nullptr);
}
#endif
