#include "Geometry/Sdf/Commands/UpdateSdfAssetCommand.h"

#include "CADacomb/Math/Formula/FormulaLuaEvaluator.h"
#include "Core/Database/Database.h"
#include "Geometry/Sdf/SdfResource.h"
#include "Region/RegionContentResolver.h"
#include <stdexcept>

UpdateSdfAssetCommand::UpdateSdfAssetCommand() {}

UpdateSdfAssetCommand::~UpdateSdfAssetCommand() {}

std::string UpdateSdfAssetCommand::getType() const
{
    return "UpdateSdfAsset";
}

int UpdateSdfAssetCommand::getVersion() const
{
    return 1;
}

std::string UpdateSdfAssetCommand::getDescription() const
{
    return "Command: UpdateSdfAsset\n"
           "Version: 1\n"
           "Purpose: Updates an existing SdfResource's Formula and smoothness.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateSdfAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"sdf\": <Sdf JSON object>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateSdfAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

std::vector<AssetAccessRequest> UpdateSdfAssetCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, AssetAccessMode::ExclusiveWrite) };
}

void UpdateSdfAssetCommand::setInput(const Polyglot::Node& node)
{
    assetGuid  = node["assetGuid"].asString();
    regionGuid = CADacomb::GUID(node["regionGuid"].asString());
    newSdf     = CADacomb::Sdf::fromJson(node["sdf"].toJson());
}

void UpdateSdfAssetCommand::execute(Database& database)
{
    Project& project   = database.getProject();
    auto     baseAsset = project.getAsset(assetGuid);
    if (!baseAsset)
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto sdfResource = std::dynamic_pointer_cast<SdfResource>(baseAsset);
    if (!sdfResource)
    {
        throw std::runtime_error(std::string("NotSdfAsset") + ": " + ("Asset is not an SdfResource"));
    }

    std::vector<CADacomb::GUID> hosts        = RegionContentResolver::getHostRegionIds(project, assetGuid);
    CADacomb::GUID              hostRegionId = !regionGuid.isEmpty() ? regionGuid : (hosts.empty() ? CADacomb::GUID() : hosts.front());
    CADacomb::Sdf               candidateSdf = sdfResource->resolveSdf(project, database.getCurrentTime(), hostRegionId);
    candidateSdf.setFormula(newSdf.getFormula());
    candidateSdf.setSmoothness(newSdf.getSmoothness());
    CADacomb::FormulaLuaEvaluator evaluator;
    std::string                   error;
    if (!evaluator.compile(candidateSdf.toStandaloneFormula(), error))
    {
        throw std::runtime_error(std::string("InvalidFormula") + ": " + (error.empty() ? "Failed to compile SDF formula" : error));
    }

    try
    {
        glm::dvec3         center = (candidateSdf.getAABB().getMin() + candidateSdf.getAABB().getMax()) * 0.5;
        std::vector<float> sample = evaluator.evaluate({ static_cast<float>(center.x), static_cast<float>(center.y), static_cast<float>(center.z) });
        if (sample.empty())
        {
            throw std::runtime_error(std::string("InvalidFormula") + ": " + ("SDF formula produced no output value"));
        }
    }
    catch (const std::exception& e)
    {
        throw std::runtime_error(std::string("InvalidFormula") + ": " + (std::string("SDF formula evaluation failed: ") + e.what()));
    }

    previousSdf = sdfResource->getSdf();
    sdfResource->setFormula(newSdf.getFormula());
    sdfResource->setSmoothness(newSdf.getSmoothness());
    executed = true;

    return;
}

bool UpdateSdfAssetCommand::isUndoable() const
{
    return executed;
}

void UpdateSdfAssetCommand::undo(Database& database)
{
    auto sdfResource = std::dynamic_pointer_cast<SdfResource>(database.getProject().getAsset(assetGuid));
    if (sdfResource)
    {
        sdfResource->setFormula(previousSdf.getFormula());
        sdfResource->setSmoothness(previousSdf.getSmoothness());
    }
}

void UpdateSdfAssetCommand::redo(Database& database)
{
    auto sdfResource = std::dynamic_pointer_cast<SdfResource>(database.getProject().getAsset(assetGuid));
    if (sdfResource)
    {
        sdfResource->setFormula(newSdf.getFormula());
        sdfResource->setSmoothness(newSdf.getSmoothness());
    }
}

size_t UpdateSdfAssetCommand::getUndoSize() const
{
    return sizeof(UpdateSdfAssetCommand) + previousSdf.getExpression().size() + newSdf.getExpression().size();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UpdateSdfAssetCommand/UpdateAndUndoRedo")
{
    Database database;
    auto     sdfResource = std::make_shared<SdfResource>();
    sdfResource->setName("EditableSdf");
    database.getProject().addAsset(sdfResource);

    CADacomb::Sdf updated("output[0] = length(float3(input[0], input[1], input[2])) - 0.8;", CADacomb::AABB3(glm::dvec3(-2.0), glm::dvec3(2.0)));
    updated.setSmoothness(0.25);

    UpdateSdfAssetCommand cmd;
    cmd.setInput({
      {       "type",                 "UpdateSdfAsset" },
      {    "version",                                1 },
      {  "assetGuid",  sdfResource->getId().toString() },
      { "regionGuid",                               "" },
      {        "sdf", Polyglot::Node(updated.toJson()) }
    });
    REQUIRE_NOTHROW(cmd.execute(database));
    CHECK(sdfResource->getSmoothness() == Catch::Approx(0.25));
    CHECK(sdfResource->getFormula().getExpression() == updated.getFormula().getExpression());

    cmd.undo(database);
    CHECK(sdfResource->getSmoothness() == Catch::Approx(0.0));

    cmd.redo(database);
    CHECK(sdfResource->getSmoothness() == Catch::Approx(0.25));
}
#endif
