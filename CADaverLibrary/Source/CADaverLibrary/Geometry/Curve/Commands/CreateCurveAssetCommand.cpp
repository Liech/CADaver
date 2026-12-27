#include "Geometry/Curve/Commands/CreateCurveAssetCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Curve/CurveAsset.h"

CreateCurveAssetCommand::CreateCurveAssetCommand() {}

CreateCurveAssetCommand::~CreateCurveAssetCommand() {}

std::string CreateCurveAssetCommand::getType() const
{
    return "CreateCurveAsset";
}

int CreateCurveAssetCommand::getVersion() const
{
    return 1;
}

std::string CreateCurveAssetCommand::getDescription() const
{
    return "Command: CreateCurveAsset\n"
           "Version: 1\n"
           "Purpose: Creates a new 3D CurveAsset (Line, Polyline, Rectangle, Circle, or Spline) in the project.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateCurveAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"curveKind\": \"Line\" | \"Polyline\" | \"Rectangle\" | \"Circle\" | \"Spline\",\n"
           "  \"controlPoints\": [[x, y, z], ...],\n"
           "  \"closed\": <bool>,\n"
           "  \"interpolate\": <bool>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateCurveAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool CreateCurveAssetCommand::isReadOnly() const
{
    return false;
}

void CreateCurveAssetCommand::setInput(const Polyglot::Node& node)
{
    assetGuid   = CADacomb::GUID(node["assetGuid"].asString());
    name        = node["name"].asString();
    curveKind   = CurveAsset::KindFromString(node["curveKind"].asString());
    closed      = node["closed"].asBool();
    interpolate = node["interpolate"].asBool();

    controlPoints.clear();
    nlohmann::json ptsJson = node["controlPoints"].toJson();
    for (const auto& ptJson : ptsJson)
    {
        controlPoints.emplace_back(ptJson.at(0).get<double>(), ptJson.at(1).get<double>(), ptJson.at(2).get<double>());
    }
}

Polyglot::Node CreateCurveAssetCommand::execute(Database& database)
{
    if (controlPoints.size() < 2)
    {
        return createErrorResponse("InvalidInput", "CurveAsset requires at least 2 control points.");
    }

    createdAsset = std::make_shared<CurveAsset>();
    createdAsset->setId(assetGuid);
    createdAsset->setName(name.empty() ? CurveAsset::KindToString(curveKind) : name);
    createdAsset->setCurveData(curveKind, controlPoints, closed, interpolate);
    createdGuid = createdAsset->getId();

    database.getProject().addAsset(createdAsset);

    return createResponse({
      { "assetGuid", createdGuid.toString() }
    });
}

bool CreateCurveAssetCommand::isUndoable() const
{
    return true;
}

void CreateCurveAssetCommand::undo(Database& database)
{
    if (!createdGuid.isEmpty() && database.getProject().hasAsset(createdGuid))
    {
        database.getProject().removeAsset(createdGuid);
        database.getSelection().clear();
    }
}

void CreateCurveAssetCommand::redo(Database& database)
{
    if (createdAsset && !database.getProject().hasAsset(createdGuid))
    {
        database.getProject().addAsset(createdAsset);
    }
}

size_t CreateCurveAssetCommand::getUndoSize() const
{
    return sizeof(CreateCurveAssetCommand) + controlPoints.size() * sizeof(glm::dvec3);
}

#ifdef ISTESTPROJECT
#include "Polyglot/Node.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateCurveAssetCommand/CreateUndoRedo")
{
    Database                database;
    CreateCurveAssetCommand cmd;
    cmd.setInput(Polyglot::Node({
      {     "assetGuid",                                            CADacomb::GUID::random().toString() },
      {          "name",                                                                   "TestSpline" },
      {     "curveKind",                                                                       "Spline" },
      { "controlPoints", { { 0.0, 0.0, 0.0 }, { 1.0, 2.0, 1.0 }, { 3.0, 1.0, 2.0 }, { 4.0, 0.0, 3.0 } } },
      {        "closed",                                                                          false },
      {   "interpolate",                                                                           true }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "CreateCurveAsset");
    CADacomb::GUID guid(res.at("assetGuid").get<std::string>());
    REQUIRE(database.getProject().hasAsset(guid));

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(guid));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(guid));
}
#endif
