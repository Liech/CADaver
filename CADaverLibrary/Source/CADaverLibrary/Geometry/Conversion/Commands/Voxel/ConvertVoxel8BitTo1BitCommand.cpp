#include "Geometry/Conversion/Commands/Voxel/ConvertVoxel8BitTo1BitCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Geometry/Voxel/Voxel8BitResource.h"
#include "Region/RegionContentResolver.h"
#include <stdexcept>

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
           "Purpose: Converts an 8-bit indexed Voxel8BitResource into a 1-bit binary Voxel1BitResource in the same host BoxRegionAsset(s).\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertVoxel8BitTo1Bit\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertVoxel8BitTo1Bit\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"assetType\": \"Voxel1BitResource\",\n"
           "  \"name\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> ConvertVoxel8BitTo1BitCommand::getRequiredAssets(const Database& database) const
{
    std::vector<AssetAccessRequest> requests = { AssetAccessRequest(assetGuid, AssetAccessMode::SharedRead) };
    std::vector<CADacomb::GUID>     hosts    = RegionContentResolver::getHostRegionIds(database.getProject(), assetGuid);
    for (const CADacomb::GUID& hostId : hosts)
    {
        requests.emplace_back(hostId, AssetAccessMode::ExclusiveWrite);
    }
    return requests;
}

void ConvertVoxel8BitTo1BitCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
}

void ConvertVoxel8BitTo1BitCommand::execute(Database& database)
{
    Project& project   = database.getProject();
    auto     baseAsset = project.getAsset(assetGuid);
    if (!baseAsset)
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto voxelAsset = std::dynamic_pointer_cast<Voxel8BitResource>(baseAsset);
    if (!voxelAsset)
    {
        throw std::runtime_error(std::string("InvalidAssetType") + ": " + ("Asset is not a Voxel8BitResource: " + assetGuid.toString()));
    }

    auto resultAsset = AssetConverter::voxel8BitTo1Bit(*voxelAsset);
    if (!resultAsset)
    {
        throw std::runtime_error(std::string("ConversionFailed") + ": " + ("Failed to convert Voxel8BitResource to Voxel1BitResource: " + voxelAsset->getName()));
    }

    hostRegionIds = RegionContentResolver::getHostRegionIds(project, assetGuid);
    resultAsset->setId(resultAssetGuid);
    createdAsset = resultAsset;

    project.addAsset(resultAsset);
    for (const CADacomb::GUID& hostId : hostRegionIds)
    {
        project.linkResource(hostId, resultAsset->getId(), "Volume");
    }

    return;
}

bool ConvertVoxel8BitTo1BitCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertVoxel8BitTo1BitCommand::undo(Database& database)
{
    Project& project = database.getProject();
    if (createdAsset)
    {
        project.removeAsset(createdAsset->getId());
    }
}

void ConvertVoxel8BitTo1BitCommand::redo(Database& database)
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
}

size_t ConvertVoxel8BitTo1BitCommand::getUndoSize() const
{
    size_t total = sizeof(ConvertVoxel8BitTo1BitCommand);
    if (createdAsset)
    {
        total += createdAsset->getSizeInBytes();
    }
    return total;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/Volume/MergeStrategy/MostPrevalentExceptMergeStrategy.h"
#include "Region/BoxRegionAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertVoxel8BitTo1BitCommand/ConvertsAndSupportsUndoRedo")
{
    Database database;
    auto     box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(4.0)));
    database.getProject().addAsset(box);

    auto voxel8 = std::make_shared<Voxel8BitResource>();
    voxel8->setName("ColoredCube");
    auto svo = std::make_unique<CADacomb::SVO<uint8_t>>(4u, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
    svo->setVoxel(glm::ivec3(1, 2, 3), static_cast<uint8_t>(5));
    voxel8->setSVO(std::move(svo));
    database.getProject().addAsset(voxel8);
    REQUIRE(database.getProject().linkResource(box->getId(), voxel8->getId(), "Volume"));

    CADacomb::GUID                createdGuid = CADacomb::GUID::random();
    ConvertVoxel8BitTo1BitCommand cmd;
    cmd.setInput(Polyglot::Node({
      {       "assetGuid", voxel8->getId().toString() },
      { "resultAssetGuid",     createdGuid.toString() }
    }));

    REQUIRE_NOTHROW(cmd.execute(database));

    auto created = std::dynamic_pointer_cast<Voxel1BitResource>(database.getProject().getAsset(createdGuid));
    REQUIRE(created != nullptr);
    CHECK(created->getType() == "Voxel1Bit");
    CHECK(created->getDimension() == 4u);
    CHECK(created->getSVO().getVoxel(glm::ivec3(1, 2, 3)));
    CHECK_FALSE(created->getSVO().getVoxel(glm::ivec3(0, 0, 0)));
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
