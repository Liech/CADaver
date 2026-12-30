#include "Geometry/Conversion/Commands/Voxel/ConvertSdfToSvoCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/SdfAsset.h"
#include "Geometry/Voxel/Voxel1BitResource.h"
#include "Region/BoxRegionAsset.h"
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
           "Purpose: Converts an SdfAsset to a volumetric VoxelAsset (SVO).\n\n"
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
    std::vector<CADacomb::GUID>  required = { assetGuid };
    std::shared_ptr<const Asset> base     = database.getProject().getAsset(assetGuid);
    if (auto sdfAsset = std::dynamic_pointer_cast<const SdfAsset>(base))
    {
        std::vector<CADacomb::GUID> linked = sdfAsset->getLinkedInputAssetIds(database.getProject());
        required.insert(required.end(), linked.begin(), linked.end());
    }
    else if (auto curveSdfAsset = std::dynamic_pointer_cast<const CurveSdfAsset>(base))
    {
        std::vector<CADacomb::GUID> linked = curveSdfAsset->getLinkedInputAssetIds(database.getProject());
        required.insert(required.end(), linked.begin(), linked.end());
    }

    std::vector<AssetAccessRequest> requests;
    requests.reserve(required.size());
    for (const CADacomb::GUID& guid : required)
    {
        AssetAccessMode mode = (deleteOrigin && guid == assetGuid) ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SnapshotCopy;
        requests.emplace_back(guid, mode);
    }
    return requests;
}

void ConvertSdfToSvoCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    dimension       = static_cast<uint32_t>(node["dimension"].asInt());
    deleteOrigin    = node["deleteOrigin"].asBool();
}

void ConvertSdfToSvoCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting SDF to SVO");

    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto sdfAsset      = std::dynamic_pointer_cast<SdfAsset>(baseAsset);
    auto curveSdfAsset = std::dynamic_pointer_cast<CurveSdfAsset>(baseAsset);
    if ((!sdfAsset && !curveSdfAsset) || bar.isCanceled())
    {
        throw std::runtime_error(std::string("NotSdfAsset") + ": " + ("Asset is not an SdfAsset"));
    }

    assetTransformation = baseAsset->getWorldTransform();

    SdfAsset evalAsset;
    evalAsset.setName(baseAsset->getName());
    evalAsset.setSdf(sdfAsset ? sdfAsset->resolveSdf(database.getProject(), database.getCurrentTime()) : curveSdfAsset->resolveSdf(database.getProject(), database.getCurrentTime()));
    CADacomb::AABB3 outBounds;
    auto            svoResource = AssetConverter::sdfToSvo(evalAsset, outBounds, dimension);
    if (!svoResource || bar.isCanceled())
    {
        throw std::runtime_error(std::string("ConversionFailed") + ": " + ("Failed to convert SDF asset to SVO"));
    }

    bar.addProgress(1);

    auto boxRegion = std::make_shared<BoxRegionAsset>();
    boxRegion->setId(resultAssetGuid);
    boxRegion->setName(svoResource->getName());
    boxRegion->setBounds(outBounds);

    Project& project = database.getProject();
    project.addAsset(boxRegion);
    project.addAsset(svoResource);
    project.setAssetTransformation(boxRegion->getId(), assetTransformation);
    project.linkResource(boxRegion->getId(), svoResource->getId(), "Volume");

    createdRegion   = boxRegion;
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
    return createdRegion != nullptr && createdResource != nullptr;
}

void ConvertSdfToSvoCommand::undo(Database& database)
{
    if (createdResource)
    {
        database.getProject().removeAsset(createdResource->getId());
    }
    if (createdRegion)
    {
        database.getProject().removeAsset(createdRegion->getId());
    }
    if (originAsset)
    {
        database.getProject().addAsset(originAsset);
        database.getProject().setAssetTransformation(originAsset->getId(), assetTransformation);
    }
}

void ConvertSdfToSvoCommand::redo(Database& database)
{
    if (createdRegion && createdResource)
    {
        Project& project = database.getProject();
        project.addAsset(createdRegion);
        project.addAsset(createdResource);
        project.setAssetTransformation(createdRegion->getId(), assetTransformation);
        project.linkResource(createdRegion->getId(), createdResource->getId(), "Volume");
    }
    if (originAsset)
    {
        database.getProject().removeAsset(originAsset->getId());
    }
}

size_t ConvertSdfToSvoCommand::getUndoSize() const
{
    return sizeof(ConvertSdfToSvoCommand) + (createdRegion ? createdRegion->getSizeInBytes() : 0) + (createdResource ? createdResource->getSizeInBytes() : 0) +
           (originAsset ? originAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertSdfToSvoCommand/ConvertAndUndoRedo")
{
    Database database;
    auto     sdfAsset = std::make_shared<SdfAsset>();
    sdfAsset->setName("SphereSdf");
    database.getProject().addAsset(sdfAsset);

    CADacomb::GUID         svoGuid = CADacomb::GUID::random();
    ConvertSdfToSvoCommand cmd;
    cmd.setInput({
      {            "type",            "ConvertSdfToSvo" },
      {         "version",                            1 },
      {       "assetGuid", sdfAsset->getId().toString() },
      { "resultAssetGuid",           svoGuid.toString() },
      {       "dimension",                           16 },
      {    "deleteOrigin",                        false }
    });
    REQUIRE_NOTHROW(cmd.execute(database));
    REQUIRE(database.getProject().hasAsset(svoGuid));
    CHECK(database.getProject().getAsset(svoGuid)->getType() == "BoxRegion");
    auto linkedVoxel = database.getProject().getLinkedAsset(svoGuid, "Volume");
    REQUIRE(linkedVoxel != nullptr);
    CHECK(linkedVoxel->getType() == "Voxel1Bit");

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(svoGuid));
    CHECK_FALSE(database.getProject().hasAsset(linkedVoxel->getId()));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(svoGuid));
    CHECK(database.getProject().getLinkedAsset(svoGuid, "Volume") != nullptr);
}
#endif
