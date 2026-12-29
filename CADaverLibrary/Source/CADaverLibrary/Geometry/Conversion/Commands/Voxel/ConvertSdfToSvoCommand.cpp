#include "Geometry/Conversion/Commands/Voxel/ConvertSdfToSvoCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/SdfAsset.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"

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

bool ConvertSdfToSvoCommand::isReadOnly() const
{
    return false;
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

Polyglot::Node ConvertSdfToSvoCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting SDF to SVO");

    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset || bar.isCanceled())
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto sdfAsset      = std::dynamic_pointer_cast<SdfAsset>(baseAsset);
    auto curveSdfAsset = std::dynamic_pointer_cast<CurveSdfAsset>(baseAsset);
    if ((!sdfAsset && !curveSdfAsset) || bar.isCanceled())
    {
        return createErrorResponse("NotSdfAsset", "Asset is not an SdfAsset");
    }

    assetTransformation = baseAsset->getWorldTransform();

    SdfAsset evalAsset;
    evalAsset.setName(baseAsset->getName());
    evalAsset.setSdf(sdfAsset ? sdfAsset->resolveSdf(database.getProject(), database.getCurrentTime()) : curveSdfAsset->resolveSdf(database.getProject(), database.getCurrentTime()));
    auto svoAsset = AssetConverter::sdfToSvo(evalAsset, dimension);
    if (!svoAsset || bar.isCanceled())
    {
        return createErrorResponse("ConversionFailed", "Failed to convert SDF asset to SVO");
    }

    bar.addProgress(1);

    svoAsset->setId(resultAssetGuid);
    database.getProject().addAsset(svoAsset);
    database.getProject().setAssetTransformation(svoAsset->getId(), assetTransformation);
    createdAsset = svoAsset;

    if (deleteOrigin)
    {
        originAsset = baseAsset;
        database.getProject().removeAsset(assetGuid);
    }

    return createResponse({
      { "assetGuid", svoAsset->getId().toString() }
    });
}

bool ConvertSdfToSvoCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertSdfToSvoCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
    if (originAsset)
    {
        database.getProject().addAsset(originAsset);
        database.getProject().setAssetTransformation(originAsset->getId(), assetTransformation);
    }
}

void ConvertSdfToSvoCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        database.getProject().setAssetTransformation(createdAsset->getId(), assetTransformation);
    }
    if (originAsset)
    {
        database.getProject().removeAsset(originAsset->getId());
    }
}

size_t ConvertSdfToSvoCommand::getUndoSize() const
{
    return sizeof(ConvertSdfToSvoCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0) + (originAsset ? originAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertSdfToSvoCommand/ConvertAndUndoRedo")
{
    Database database;
    auto     sdfAsset = std::make_shared<SdfAsset>();
    sdfAsset->setName("SphereSdf");
    database.getProject().addAsset(sdfAsset);

    ConvertSdfToSvoCommand cmd;
    cmd.setInput({
      {            "type",                   "ConvertSdfToSvo" },
      {         "version",                                   1 },
      {       "assetGuid",        sdfAsset->getId().toString() },
      { "resultAssetGuid", CADacomb::GUID::random().toString() },
      {       "dimension",                                  16 },
      {    "deleteOrigin",                               false }
    });
    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type").get<std::string>() == "ConvertSdfToSvo");

    CADacomb::GUID svoGuid(result.at("assetGuid").get<std::string>());
    REQUIRE(database.getProject().hasAsset(svoGuid));
    CHECK(database.getProject().getAsset(svoGuid)->getType() == "Voxel1Bit");

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(svoGuid));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(svoGuid));
}
#endif
