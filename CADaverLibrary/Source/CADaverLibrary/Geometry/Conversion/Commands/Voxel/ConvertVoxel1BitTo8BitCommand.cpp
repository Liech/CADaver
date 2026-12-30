#include "Geometry/Conversion/Commands/Voxel/ConvertVoxel1BitTo8BitCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Geometry/Voxel/Voxel8BitResource.h"
#include "Region/RegionContentResolver.h"
#include <algorithm>
#include <stdexcept>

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
           "Purpose: Converts a 1-bit binary Voxel1BitResource into an 8-bit indexed Voxel8BitResource in the same host BoxRegionAsset(s).\n\n"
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
           "  \"assetType\": \"Voxel8BitResource\",\n"
           "  \"name\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> ConvertVoxel1BitTo8BitCommand::getRequiredAssets(const Database& database) const
{
    std::vector<AssetAccessRequest> requests = { AssetAccessRequest(assetGuid, deleteOrigin ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SharedRead) };
    std::vector<CADacomb::GUID>     hosts    = RegionContentResolver::getHostRegionIds(database.getProject(), assetGuid);
    for (const CADacomb::GUID& hostId : hosts)
    {
        requests.emplace_back(hostId, AssetAccessMode::ExclusiveWrite);
    }
    return requests;
}

void ConvertVoxel1BitTo8BitCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    fillIndex       = static_cast<uint8_t>(std::clamp(node["fillIndex"].asInt(), 1, 255));
    deleteOrigin    = node["deleteOrigin"].asBool();
}

void ConvertVoxel1BitTo8BitCommand::execute(Database& database)
{
    Project& project   = database.getProject();
    auto     baseAsset = project.getAsset(assetGuid);
    if (!baseAsset)
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto voxelAsset = std::dynamic_pointer_cast<Voxel1BitResource>(baseAsset);
    if (!voxelAsset)
    {
        throw std::runtime_error(std::string("InvalidAssetType") + ": " + ("Asset is not a Voxel1BitResource: " + assetGuid.toString()));
    }

    auto resultAsset = AssetConverter::voxel1BitTo8Bit(*voxelAsset, fillIndex);
    if (!resultAsset)
    {
        throw std::runtime_error(std::string("ConversionFailed") + ": " + ("Failed to convert Voxel1BitResource to Voxel8BitResource: " + voxelAsset->getName()));
    }

    hostRegionIds = RegionContentResolver::getHostRegionIds(project, assetGuid);
    resultAsset->setId(resultAssetGuid);
    createdAsset = resultAsset;
    originAsset  = voxelAsset;

    project.addAsset(resultAsset);
    for (const CADacomb::GUID& hostId : hostRegionIds)
    {
        project.linkResource(hostId, resultAsset->getId(), "Volume");
    }
    if (deleteOrigin)
    {
        project.removeAsset(originAsset->getId());
    }

    return;
}

bool ConvertVoxel1BitTo8BitCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertVoxel1BitTo8BitCommand::undo(Database& database)
{
    Project& project = database.getProject();
    if (createdAsset)
    {
        project.removeAsset(createdAsset->getId());
    }
    if (deleteOrigin && originAsset)
    {
        project.addAsset(originAsset);
        for (const CADacomb::GUID& hostId : hostRegionIds)
        {
            project.linkResource(hostId, originAsset->getId(), "Volume");
        }
    }
}

void ConvertVoxel1BitTo8BitCommand::redo(Database& database)
{
    Project& project = database.getProject();
    if (createdAsset)
    {
        project.addAsset(createdAsset);
        for (const CADacomb::GUID& hostId : hostRegionIds)
        {
            project.linkResource(hostId, createdAsset->getId(), "Volume");
        }
    }
    if (deleteOrigin && originAsset)
    {
        project.removeAsset(originAsset->getId());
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
#include "Region/BoxRegionAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertVoxel1BitTo8BitCommand/ConvertsAndSupportsUndoRedo")
{
    Database database;
    auto     box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(4.0)));
    database.getProject().addAsset(box);

    auto voxel1 = std::make_shared<Voxel1BitResource>();
    voxel1->setName("BinaryCube");
    auto svo = std::make_unique<CADacomb::SVO<bool>>(4u, false);
    svo->setVoxel(glm::ivec3(1, 2, 3), true);
    voxel1->setSVO(std::move(svo));
    database.getProject().addAsset(voxel1);
    REQUIRE(database.getProject().linkResource(box->getId(), voxel1->getId(), "Volume"));

    CADacomb::GUID                createdGuid = CADacomb::GUID::random();
    ConvertVoxel1BitTo8BitCommand cmd;
    cmd.setInput(Polyglot::Node({
      {       "assetGuid", voxel1->getId().toString() },
      { "resultAssetGuid",     createdGuid.toString() },
      {       "fillIndex",                          7 },
      {    "deleteOrigin",                      false }
    }));

    REQUIRE_NOTHROW(cmd.execute(database));

    auto created = std::dynamic_pointer_cast<Voxel8BitResource>(database.getProject().getAsset(createdGuid));
    REQUIRE(created != nullptr);
    CHECK(created->getType() == "Voxel8Bit");
    CHECK(created->getDimension() == 4u);
    CHECK(created->getSVO().getVoxel(glm::ivec3(1, 2, 3)) == 7u);
    CHECK(created->getSVO().getVoxel(glm::ivec3(0, 0, 0)) == 0u);
    std::vector<CADacomb::GUID> hosts = RegionContentResolver::getHostRegionIds(database.getProject(), createdGuid);
    REQUIRE(hosts.size() == 1);
    CHECK(hosts[0] == box->getId());

    cmd.undo(database);
    CHECK(database.getProject().getAsset(createdGuid) == nullptr);
    cmd.redo(database);
    CHECK(database.getProject().getAsset(createdGuid) != nullptr);
    CHECK(RegionContentResolver::getHostRegionIds(database.getProject(), createdGuid).size() == 1);
}
#endif
