#include "Geometry/Conversion/Commands/ConvertSdfToStlCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/SdfAsset.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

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
           "Purpose: Converts an SdfAsset to a TriangulationAsset using SurfaceNets.\n\n"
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

bool ConvertSdfToStlCommand::isReadOnly() const
{
    return false;
}

std::vector<AssetAccessRequest> ConvertSdfToStlCommand::getRequiredAssets(const Database& database) const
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

void ConvertSdfToStlCommand::setInput(const Polyglot::Node& node)
{
    assetGuid       = node["assetGuid"].asString();
    resultAssetGuid = CADacomb::GUID(node["resultAssetGuid"].asString());
    resolution      = static_cast<uint32_t>(node["resolution"].asInt());
    deleteOrigin    = node["deleteOrigin"].asBool();
}

Polyglot::Node ConvertSdfToStlCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Converting SDF to STL");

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
    auto stlAsset = AssetConverter::sdfToStl(evalAsset, resolution);
    if (!stlAsset || bar.isCanceled())
    {
        return createErrorResponse("ConversionFailed", "Failed to convert SDF asset to STL");
    }

    bar.addProgress(1);

    stlAsset->setId(resultAssetGuid);
    database.getProject().addAsset(stlAsset);
    database.getProject().setAssetTransformation(stlAsset->getId(), assetTransformation);
    createdAsset = stlAsset;

    if (deleteOrigin)
    {
        originAsset = baseAsset;
        database.getProject().removeAsset(assetGuid);
    }

    return createResponse({
      { "assetGuid", stlAsset->getId().toString() }
    });
}

bool ConvertSdfToStlCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void ConvertSdfToStlCommand::undo(Database& database)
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

void ConvertSdfToStlCommand::redo(Database& database)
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

size_t ConvertSdfToStlCommand::getUndoSize() const
{
    return sizeof(ConvertSdfToStlCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0) + (originAsset ? originAsset->getSizeInBytes() : 0);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertSdfToStlCommand/ConvertAndUndoRedo")
{
    Database database;
    auto     sdfAsset = std::make_shared<SdfAsset>();
    sdfAsset->setName("SphereSdf");
    database.getProject().addAsset(sdfAsset);

    ConvertSdfToStlCommand cmd;
    cmd.setInput({
      {            "type",                   "ConvertSdfToStl" },
      {         "version",                                   1 },
      {       "assetGuid",        sdfAsset->getId().toString() },
      { "resultAssetGuid", CADacomb::GUID::random().toString() },
      {      "resolution",                                  16 },
      {    "deleteOrigin",                               false }
    });
    nlohmann::json result = cmd.execute(database).toJson();
    CHECK(result.at("type").get<std::string>() == "ConvertSdfToStl");

    CADacomb::GUID stlGuid(result.at("assetGuid").get<std::string>());
    REQUIRE(database.getProject().hasAsset(stlGuid));
    CHECK(database.getProject().getAsset(stlGuid)->getType() == "Triangulation");

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(stlGuid));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(stlGuid));
}
#endif
