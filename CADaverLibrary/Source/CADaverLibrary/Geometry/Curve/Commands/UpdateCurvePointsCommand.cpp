#include "Geometry/Curve/Commands/UpdateCurvePointsCommand.h"

#include "Geometry/Curve/CurveAsset.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "Core/Database/Database.h"
#include "Geometry/Curve/CurvePort.h"

UpdateCurvePointsCommand::UpdateCurvePointsCommand() {}

UpdateCurvePointsCommand::~UpdateCurvePointsCommand() {}

std::string UpdateCurvePointsCommand::getType() const
{
    return "UpdateCurvePoints";
}

int UpdateCurvePointsCommand::getVersion() const
{
    return 1;
}

std::string UpdateCurvePointsCommand::getDescription() const
{
    return "Command: UpdateCurvePoints\n"
           "Version: 1\n"
           "Purpose: Updates control points (and optionally closed/interpolate flags) of a CurveAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateCurvePoints\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"controlPoints\": [[x, y, z], ...],\n"
           "  \"closed\": <bool>,\n"
           "  \"interpolate\": <bool>,\n"
           "  \"mergeGuid\": <optional string>\n"
           "}";
}

void UpdateCurvePointsCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());

    newPoints.clear();
    nlohmann::json ptsJson = node["controlPoints"].toJson();
    for (const auto& ptJson : ptsJson)
    {
        newPoints.emplace_back(ptJson.at(0).get<double>(), ptJson.at(1).get<double>(), ptJson.at(2).get<double>());
    }

    hasFlags       = true;
    newClosed      = node["closed"].asBool();
    newInterpolate = node["interpolate"].asBool();
}

Polyglot::Node UpdateCurvePointsCommand::execute(Database& database)
{
    if (!database.getProject().hasAsset(assetGuid))
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto curveAsset = std::dynamic_pointer_cast<CurveAsset>(database.getProject().getAsset(assetGuid));
    if (!curveAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a CurveAsset: " + assetGuid.toString());
    }

    if (newPoints.size() < 2)
    {
        return createErrorResponse("InvalidInput", "CurveAsset requires at least 2 control points.");
    }

    previousPoints  = curveAsset->getControlPoints();
    previousClosed  = curveAsset->isClosed();
    prevInterpolate = curveAsset->isInterpolating();

    if (hasFlags)
    {
        curveAsset->setCurveData(curveAsset->getCurveKind(), newPoints, newClosed, newInterpolate);
    }
    else
    {
        newClosed      = previousClosed;
        newInterpolate = prevInterpolate;
        curveAsset->setControlPoints(newPoints);
    }

    syncCurvePorts(database, *curveAsset);

    return createResponse({
      { "assetGuid", assetGuid.toString() }
    });
}

bool UpdateCurvePointsCommand::isUndoable() const
{
    return true;
}

void UpdateCurvePointsCommand::undo(Database& database)
{
    if (!database.getProject().hasAsset(assetGuid))
    {
        return;
    }

    auto curveAsset = std::dynamic_pointer_cast<CurveAsset>(database.getProject().getAsset(assetGuid));
    if (curveAsset)
    {
        curveAsset->setCurveData(curveAsset->getCurveKind(), previousPoints, previousClosed, prevInterpolate);
        syncCurvePorts(database, *curveAsset);
    }
}

void UpdateCurvePointsCommand::redo(Database& database)
{
    if (!database.getProject().hasAsset(assetGuid))
    {
        return;
    }

    auto curveAsset = std::dynamic_pointer_cast<CurveAsset>(database.getProject().getAsset(assetGuid));
    if (curveAsset)
    {
        curveAsset->setCurveData(curveAsset->getCurveKind(), newPoints, newClosed, newInterpolate);
        syncCurvePorts(database, *curveAsset);
    }
}

void UpdateCurvePointsCommand::syncCurvePorts(Database& database, const CurveAsset& curveAsset) const
{
    std::shared_ptr<CADacomb::SceneGraph::SceneNode> node = database.getProject().getAssetRegistry().getSceneNode(curveAsset.getId()).lock();
    if (node == nullptr)
    {
        return;
    }

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : node->getPorts())
    {
        std::shared_ptr<CurvePort> curvePort = std::dynamic_pointer_cast<CurvePort>(port);
        if (curvePort != nullptr)
        {
            curvePort->setSampler(curveAsset.getSampler());
        }
    }
}

size_t UpdateCurvePointsCommand::getUndoSize() const
{
    return sizeof(UpdateCurvePointsCommand) + (newPoints.size() + previousPoints.size()) * sizeof(glm::dvec3);
}

bool UpdateCurvePointsCommand::isMergeable() const
{
    return true;
}

bool UpdateCurvePointsCommand::merge(const Command& other)
{
    const UpdateCurvePointsCommand* otherCmd = dynamic_cast<const UpdateCurvePointsCommand*>(&other);
    if (!otherCmd || otherCmd->assetGuid != assetGuid)
    {
        return false;
    }

    newPoints      = otherCmd->newPoints;
    newClosed      = otherCmd->newClosed;
    newInterpolate = otherCmd->newInterpolate;
    hasFlags       = hasFlags || otherCmd->hasFlags;
    return true;
}

#ifdef ISTESTPROJECT
#include "Polyglot/Node.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UpdateCurvePointsCommand/UpdateAndUndo")
{
    Database database;
    auto     curve = std::make_shared<CurveAsset>();
    curve->setCurveData(CurveKind::Line, { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0) }, false, true);
    database.getProject().addAsset(curve);

    UpdateCurvePointsCommand cmd;
    cmd.setInput(Polyglot::Node({
      {     "assetGuid",                curve->getId().toString() },
      { "controlPoints", { { 0.0, 0.0, 0.0 }, { 5.0, 2.0, 1.0 } } },
      {        "closed",                                    false },
      {   "interpolate",                                     true }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "UpdateCurvePoints");
    CHECK(curve->getControlPoints()[1].x == Catch::Approx(5.0));

    cmd.undo(database);
    CHECK(curve->getControlPoints()[1].x == Catch::Approx(1.0));
}
#endif
