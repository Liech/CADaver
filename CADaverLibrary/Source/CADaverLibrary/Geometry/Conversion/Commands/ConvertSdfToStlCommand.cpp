#include "Geometry/Conversion/Commands/ConvertSdfToStlCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Sdf/CurveSdfResource.h"
#include "Geometry/Sdf/SdfResource.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Region/BoxRegionAsset.h"
#include "Region/RegionContentResolver.h"
#include <stdexcept>

ConvertSdfToStlCommand::ConvertSdfToStlCommand() {}

ConvertSdfToStlCommand::~ConvertSdfToStlCommand() {}

std::string ConvertSdfToStlCommand::getType() const
{
    return "ConvertSdfToStl";
}

int ConvertSdfToStlCommand::getVersion() const
{
    return 1;
}

std::string ConvertSdfToStlCommand::getDescription() const
{
    return "Command: ConvertSdfToStl\n"
           "Version: 1\n"
           "Purpose: Converts an SdfResource or CurveSdfResource to a TriangulationAsset using SurfaceNets.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertSdfToStl\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"resolution\": <uint>,\n"
           "  \"deleteOrigin\": <bool>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertSdfToStl\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> ConvertSdfToStlCommand::getRequiredAssets(const Database& database) const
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
    requests.reserve(required.size() + 1);
    for (const CADacomb::GUID& guid : required)
    {
        AssetAccessMode mode = (deleteOrigin && guid == assetGuid) ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SnapshotCopy;
        requests.emplace_back(guid, mode);
    }

    if (!regionGuid.isEmpty())
    {
        requests.emplace_back(regionGuid, AssetAccessMode::SharedRead);
    }
    else
    {
        std::vector<CADacomb::GUID> hosts = RegionContentResolver::getHostRegionIds(project, assetGuid);
        if (!hosts.empty())
        {
            requests.emplace_back(hosts.front(), AssetAccessMode::SharedRead);
        }
    }
    return requests;
}

void ConvertSdfToStlCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    regionGuid      = CADacomb::GUID(node["regionGuid"].asString());
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    resolution      = static_cast<uint32_t>(node["resolution"].asInt());
    deleteOrigin    = node["deleteOrigin"].asBool();
}

void ConvertSdfToStlCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting SDF to STL");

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

    hostRegionIds               = RegionContentResolver::getHostRegionIds(project, assetGuid);
    CADacomb::GUID hostRegionId = !regionGuid.isEmpty() ? regionGuid : (hostRegionIds.empty() ? CADacomb::GUID() : hostRegionIds.front());
    assetTransformation         = glm::dmat4(1.0);
    if (!hostRegionId.isEmpty())
    {
        if (auto box = std::dynamic_pointer_cast<const BoxRegionAsset>(project.getAsset(hostRegionId)))
        {
            assetTransformation = box->getWorldTransform();
        }
    }

    CADacomb::Sdf resolvedSdf =
      sdfResource ? sdfResource->resolveSdf(project, database.getCurrentTime(), hostRegionId) : curveSdfResource->resolveSdf(project, database.getCurrentTime(), hostRegionId);
    auto stlAsset = AssetConverter::sdfToStl(resolvedSdf, baseAsset->getName(), resolution);
    if (!stlAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("ConversionFailed") + ": " + ("Failed to convert SDF asset to STL"));
    }

    bar.addProgress(1);

    stlAsset->setId(resultAssetGuid);
    project.addAsset(stlAsset);
    project.setAssetTransformation(stlAsset->getId(), assetTransformation);
    createdAsset = stlAsset;

    if (deleteOrigin)
    {
        originAsset = baseAsset;
        project.removeAsset(assetGuid);
    }

    return;
}

bool ConvertSdfToStlCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertSdfToStlCommand::undo(Database& database)
{
    Project& project = database.getProject();
    if (createdAsset)
    {
        project.removeAsset(createdAsset->getId());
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

void ConvertSdfToStlCommand::redo(Database& database)
{
    Project& project = database.getProject();
    if (createdAsset)
    {
        project.addAsset(createdAsset);
        project.setAssetTransformation(createdAsset->getId(), assetTransformation);
    }
    if (originAsset)
    {
        project.removeAsset(originAsset->getId());
    }
}

size_t ConvertSdfToStlCommand::getUndoSize() const
{
    return sizeof(ConvertSdfToStlCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0) + (originAsset ? originAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertSdfToStlCommand/ConvertAndUndoRedo")
{
    Database database;
    auto     box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(-1.0), glm::dvec3(1.0)));
    database.getProject().addAsset(box);

    auto sdfResource = std::make_shared<SdfResource>();
    sdfResource->setName("SphereSdf");
    database.getProject().addAsset(sdfResource);
    REQUIRE(database.getProject().linkResource(box->getId(), sdfResource->getId(), "Volume"));

    CADacomb::GUID         stlGuid = CADacomb::GUID::random();
    ConvertSdfToStlCommand cmd;
    cmd.setInput({
      {            "type",               "ConvertSdfToStl" },
      {         "version",                               1 },
      {       "assetGuid", sdfResource->getId().toString() },
      {      "regionGuid",         box->getId().toString() },
      { "resultAssetGuid",              stlGuid.toString() },
      {      "resolution",                              16 },
      {    "deleteOrigin",                           false }
    });
    REQUIRE_NOTHROW(cmd.execute(database));
    REQUIRE(database.getProject().hasAsset(stlGuid));
    CHECK(database.getProject().getAsset(stlGuid)->getType() == "Triangulation");

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(stlGuid));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(stlGuid));
}
#endif
