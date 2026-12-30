#include "Geometry/Conversion/Commands/Voxel/ConvertSdfToSvoCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Sdf/CurveSdfResource.h"
#include "Geometry/Sdf/SdfResource.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Region/BoxRegionAsset.h"
#include "Region/RegionContentResolver.h"
#include <stdexcept>

ConvertSdfToSvoCommand::ConvertSdfToSvoCommand() {}

ConvertSdfToSvoCommand::~ConvertSdfToSvoCommand() {}

std::string ConvertSdfToSvoCommand::getType() const
{
    return "ConvertSdfToSvo";
}

int ConvertSdfToSvoCommand::getVersion() const
{
    return 1;
}

std::string ConvertSdfToSvoCommand::getDescription() const
{
    return "Command: ConvertSdfToSvo\n"
           "Version: 1\n"
           "Purpose: Converts an SdfResource or CurveSdfResource to a Voxel1BitResource linked into the same host BoxRegionAsset(s).\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertSdfToSvo\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"dimension\": <uint>,\n"
           "  \"deleteOrigin\": <bool>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertSdfToSvo\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> ConvertSdfToSvoCommand::getRequiredAssets(const Database& database) const
{
    const Project&               project  = database.getProject();
    std::vector<CADacomb::GUID>  required = { assetGuid };
    std::shared_ptr<const Asset> base     = project.getAsset(assetGuid);
    if (auto sdfResource = std::dynamic_pointer_cast<const SdfResource>(base))
    {
        std::vector<CADacomb::GUID> linked = sdfResource->getLinkedInputAssetIds(project);
        required.insert(required.end(), linked.begin(), linked.end());
    }
    else if (auto curveSdfResource = std::dynamic_pointer_cast<const CurveSdfResource>(base))
    {
        std::vector<CADacomb::GUID> linked = curveSdfResource->getLinkedInputAssetIds(project);
        required.insert(required.end(), linked.begin(), linked.end());
    }

    std::vector<AssetAccessRequest> requests;
    requests.reserve(required.size() + 2);
    for (const CADacomb::GUID& guid : required)
    {
        AssetAccessMode mode = (deleteOrigin && guid == assetGuid) ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SnapshotCopy;
        requests.emplace_back(guid, mode);
    }

    if (!regionGuid.isEmpty())
    {
        requests.emplace_back(regionGuid, AssetAccessMode::ExclusiveWrite);
    }
    else
    {
        for (const CADacomb::GUID& hostId : RegionContentResolver::getHostRegionIds(project, assetGuid))
        {
            requests.emplace_back(hostId, AssetAccessMode::ExclusiveWrite);
        }
    }
    return requests;
}

void ConvertSdfToSvoCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    regionGuid      = CADacomb::GUID(node["regionGuid"].asString());
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    dimension       = static_cast<uint32_t>(node["dimension"].asInt());
    deleteOrigin    = node["deleteOrigin"].asBool();
}

void ConvertSdfToSvoCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting SDF to SVO");

    Project& project   = database.getProject();
    auto     baseAsset = project.getAsset(assetGuid);
    if (!baseAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto sdfResource      = std::dynamic_pointer_cast<SdfResource>(baseAsset);
    auto curveSdfResource = std::dynamic_pointer_cast<CurveSdfResource>(baseAsset);
    if ((!sdfResource && !curveSdfResource) || bar.isCanceled())
    {
        throw std::runtime_error(std::string("NotSdfAsset") + ": " + ("Asset is not an SdfResource or CurveSdfResource"));
    }

    if (!regionGuid.isEmpty())
    {
        hostRegionIds = { regionGuid };
    }
    else
    {
        hostRegionIds = RegionContentResolver::getHostRegionIds(project, assetGuid);
    }
    CADacomb::GUID hostRegionId = hostRegionIds.empty() ? CADacomb::GUID() : hostRegionIds.front();
    CADacomb::Sdf  resolvedSdf =
      sdfResource ? sdfResource->resolveSdf(project, database.getCurrentTime(), hostRegionId) : curveSdfResource->resolveSdf(project, database.getCurrentTime(), hostRegionId);

    auto svoResource = AssetConverter::sdfToSvo(resolvedSdf, baseAsset->getName(), dimension);
    if (!svoResource || bar.isCanceled())
    {
        throw std::runtime_error(std::string("ConversionFailed") + ": " + ("Failed to convert SDF asset to SVO"));
    }

    bar.addProgress(1);

    svoResource->setId(resultAssetGuid);
    project.addAsset(svoResource);
    for (const CADacomb::GUID& hostId : hostRegionIds)
    {
        project.linkResource(hostId, svoResource->getId(), "Volume");
    }

    createdResource = svoResource;

    if (deleteOrigin)
    {
        originAsset = baseAsset;
        project.removeAsset(assetGuid);
    }

    return;
}

bool ConvertSdfToSvoCommand::isUndoable() const
{
    return createdResource != nullptr;
}

void ConvertSdfToSvoCommand::undo(Database& database)
{
    Project& project = database.getProject();
    if (createdResource)
    {
        project.removeAsset(createdResource->getId());
    }
    if (originAsset)
    {
        project.addAsset(originAsset);
        for (const CADacomb::GUID& hostId : hostRegionIds)
        {
            project.linkResource(hostId, originAsset->getId(), "Volume");
        }
    }
}

void ConvertSdfToSvoCommand::redo(Database& database)
{
    Project& project = database.getProject();
    if (createdResource)
    {
        project.addAsset(createdResource);
        for (const CADacomb::GUID& hostId : hostRegionIds)
        {
            project.linkResource(hostId, createdResource->getId(), "Volume");
        }
    }
    if (originAsset)
    {
        project.removeAsset(originAsset->getId());
    }
}

size_t ConvertSdfToSvoCommand::getUndoSize() const
{
    return sizeof(ConvertSdfToSvoCommand) + (createdResource ? createdResource->getSizeInBytes() : 0) + (originAsset ? originAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertSdfToSvoCommand/ConvertInSameBoxAndUndoRedo")
{
    Database database;
    auto     box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(-1.0), glm::dvec3(1.0)));
    database.getProject().addAsset(box);

    auto sdfResource = std::make_shared<SdfResource>();
    sdfResource->setName("SphereSdf");
    database.getProject().addAsset(sdfResource);
    REQUIRE(database.getProject().linkResource(box->getId(), sdfResource->getId(), "Volume"));

    CADacomb::GUID         svoGuid = CADacomb::GUID::random();
    ConvertSdfToSvoCommand cmd;
    cmd.setInput({
      {            "type",               "ConvertSdfToSvo" },
      {         "version",                               1 },
      {       "assetGuid", sdfResource->getId().toString() },
      {      "regionGuid",         box->getId().toString() },
      { "resultAssetGuid",              svoGuid.toString() },
      {       "dimension",                              16 },
      {    "deleteOrigin",                           false }
    });
    REQUIRE_NOTHROW(cmd.execute(database));
    REQUIRE(database.getProject().hasAsset(svoGuid));
    CHECK(database.getProject().getAsset(svoGuid)->getType() == "Voxel1Bit");
    std::vector<CADacomb::GUID> hosts = RegionContentResolver::getHostRegionIds(database.getProject(), svoGuid);
    REQUIRE(hosts.size() == 1);
    CHECK(hosts[0] == box->getId());

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(svoGuid));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(svoGuid));
    CHECK(RegionContentResolver::getHostRegionIds(database.getProject(), svoGuid).size() == 1);
}
#endif
