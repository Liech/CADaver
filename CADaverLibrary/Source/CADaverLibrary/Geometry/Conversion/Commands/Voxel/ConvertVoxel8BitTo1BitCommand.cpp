#include "Geometry/Conversion/Commands/Voxel/ConvertVoxel8BitTo1BitCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"

ConvertVoxel8BitTo1BitCommand::ConvertVoxel8BitTo1BitCommand() {}

ConvertVoxel8BitTo1BitCommand::~ConvertVoxel8BitTo1BitCommand() {}

std::string ConvertVoxel8BitTo1BitCommand::getType() const
{
    return "ConvertVoxel8BitTo1Bit";
}

int ConvertVoxel8BitTo1BitCommand::getVersion() const
{
    return 1;
}

std::string ConvertVoxel8BitTo1BitCommand::getDescription() const
{
    return "Command: ConvertVoxel8BitTo1Bit\n"
           "Version: 1\n"
           "Purpose: Converts an 8-bit indexed VoxelAsset8Bit into a 1-bit binary VoxelAsset1Bit.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertVoxel8BitTo1Bit\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"deleteOrigin\": <boolean (optional, default: false)>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertVoxel8BitTo1Bit\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"assetType\": \"Voxel1Bit\",\n"
           "  \"name\": <string>\n"
           "}";
}

bool ConvertVoxel8BitTo1BitCommand::isReadOnly() const
{
    return false;
}

std::vector<AssetAccessRequest> ConvertVoxel8BitTo1BitCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, deleteOrigin ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SharedRead) };
}

void ConvertVoxel8BitTo1BitCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    deleteOrigin    = node["deleteOrigin"].asBool();
}

Polyglot::Node ConvertVoxel8BitTo1BitCommand::execute(Database& database)
{
    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto voxelAsset = std::dynamic_pointer_cast<VoxelAsset8Bit>(baseAsset);
    if (!voxelAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a VoxelAsset8Bit: " + assetGuid.toString());
    }

    auto resultAsset = AssetConverter::voxel8BitTo1Bit(*voxelAsset);
    if (!resultAsset)
    {
        return createErrorResponse("ConversionFailed", "Failed to convert VoxelAsset8Bit to VoxelAsset1Bit: " + voxelAsset->getName());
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

bool ConvertVoxel8BitTo1BitCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertVoxel8BitTo1BitCommand::undo(Database& database)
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

void ConvertVoxel8BitTo1BitCommand::redo(Database& database)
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

size_t ConvertVoxel8BitTo1BitCommand::getUndoSize() const
{
    size_t total = sizeof(ConvertVoxel8BitTo1BitCommand);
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
#include "CADacomb/Geometry/Volume/MergeStrategy/MostPrevalentExceptMergeStrategy.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertVoxel8BitTo1BitCommand/ConvertsAndSupportsUndoRedo")
{
    Database database;
    auto     voxel8 = std::make_shared<VoxelAsset8Bit>();
    voxel8->setName("ColoredCube");
    auto svo = std::make_unique<CADacomb::SVO<uint8_t>>(4u, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
    svo->setVoxel(glm::ivec3(1, 2, 3), static_cast<uint8_t>(5));
    voxel8->setSVO(std::move(svo));
    voxel8->setAABB(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(4.0)));
    database.getProject().addAsset(voxel8);

    ConvertVoxel8BitTo1BitCommand cmd;
    cmd.setInput(Polyglot::Node({
      {       "assetGuid",          voxel8->getId().toString() },
      { "resultAssetGuid", CADacomb::GUID::random().toString() },
      {    "deleteOrigin",                               false }
    }));

    Polyglot::Node res = cmd.execute(database);
    REQUIRE(res["type"].asString() == "ConvertVoxel8BitTo1Bit");
    CHECK(res["assetType"].asString() == "Voxel1Bit");

    CADacomb::GUID createdGuid(res["assetGuid"].asString());
    auto           created = std::dynamic_pointer_cast<VoxelAsset1Bit>(database.getProject().getAsset(createdGuid));
    REQUIRE(created != nullptr);
    CHECK(created->getDimension() == 4u);
    CHECK(created->getSVO().getVoxel(glm::ivec3(1, 2, 3)));
    CHECK_FALSE(created->getSVO().getVoxel(glm::ivec3(0, 0, 0)));

    cmd.undo(database);
    CHECK(database.getProject().getAsset(createdGuid) == nullptr);
    cmd.redo(database);
    CHECK(database.getProject().getAsset(createdGuid) != nullptr);
}
#endif
