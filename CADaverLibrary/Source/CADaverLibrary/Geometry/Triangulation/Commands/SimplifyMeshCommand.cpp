#include "Geometry/Triangulation/Commands/SimplifyMeshCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Conversion/AssetConverter.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include <stdexcept>

SimplifyMeshCommand::SimplifyMeshCommand() {}

SimplifyMeshCommand::~SimplifyMeshCommand() {}

std::string SimplifyMeshCommand::getType() const
{
    return "SimplifyMesh";
}

int SimplifyMeshCommand::getVersion() const
{
    return 1;
}

std::string SimplifyMeshCommand::getDescription() const
{
    return "Command: SimplifyMesh\n"
           "Version: 1\n"
           "Purpose: Simplifies a triangulation mesh asset by target percentage or target triangle count.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SimplifyMesh\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"mode\": \"Percent\" | \"TriangleCount\",\n"
           "  \"targetPercent\": <double>,\n"
           "  \"targetTriangleCount\": <size_t>,\n"
           "  \"deleteOrigin\": <bool>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SimplifyMesh\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"triangleCount\": <size_t>\n"
           "}";
}

std::vector<AssetAccessRequest> SimplifyMeshCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, deleteOrigin ? AssetAccessMode::ExclusiveWrite : AssetAccessMode::SharedRead) };
}

void SimplifyMeshCommand::setInput(const Polyglot::Node& node)
{
    assetGuid           = node["assetGuid"].asString();
    resultAssetGuid     = CADacomb::GUID(node["resultAssetGuid"].asString());
    mode                = node["mode"].asString();
    targetPercent       = node["targetPercent"].asDouble();
    targetTriangleCount = static_cast<size_t>(node["targetTriangleCount"].asInt());
    deleteOrigin        = node["deleteOrigin"].asBool();
}

void SimplifyMeshCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(1, "Simplifying mesh");

    auto baseAsset = database.getProject().getAsset(assetGuid);
    if (!baseAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    auto triAsset = std::dynamic_pointer_cast<TriangulationAsset>(baseAsset);
    if (!triAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("NotTriangulationAsset") + ": " + ("Asset is not a TriangulationAsset"));
    }

    assetTransformation = baseAsset->getWorldTransform();

    std::shared_ptr<TriangulationAsset> resultAsset;
    if (mode == "Percent")
    {
        resultAsset = AssetConverter::simplifyMeshByPercent(*triAsset, targetPercent);
    }
    else if (mode == "TriangleCount")
    {
        resultAsset = AssetConverter::simplifyMeshByTriangleCount(*triAsset, targetTriangleCount);
    }
    else
    {
        throw std::runtime_error(std::string("InvalidMode") + ": " + ("Invalid simplification mode: " + mode));
    }

    if (!resultAsset || bar.isCanceled())
    {
        throw std::runtime_error(std::string("SimplificationFailed") + ": " + ("Failed to simplify mesh asset"));
    }

    bar.addProgress(1);

    resultAsset->setId(resultAssetGuid);
    database.getProject().addAsset(resultAsset);
    database.getProject().setAssetTransformation(resultAsset->getId(), assetTransformation);
    createdAsset = resultAsset;

    if (deleteOrigin)
    {
        originAsset = baseAsset;
        database.getProject().removeAsset(assetGuid);
    }

    size_t triangleCount = resultAsset->getTriangulation().indices.size() / 3;
    return;
}

bool SimplifyMeshCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void SimplifyMeshCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
    if (deleteOrigin && originAsset)
    {
        database.getProject().addAsset(originAsset);
        database.getProject().setAssetTransformation(originAsset->getId(), assetTransformation);
    }
}

void SimplifyMeshCommand::redo(Database& database)
{
    if (deleteOrigin && originAsset)
    {
        database.getProject().removeAsset(originAsset->getId());
    }
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        database.getProject().setAssetTransformation(createdAsset->getId(), assetTransformation);
    }
}

size_t SimplifyMeshCommand::getUndoSize() const
{
    size_t size = sizeof(SimplifyMeshCommand);
    if (originAsset)
    {
        size += originAsset->getSizeInBytes();
    }
    if (createdAsset)
    {
        size += createdAsset->getSizeInBytes();
    }
    return size;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "Polyglot/Node.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("SimplifyMeshCommand/SimplifyByPercentAndCount")
{
    Database database;
    auto     triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setName("Sphere.stl");
    auto   sphere   = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::sphere(20, 10, 1.0f));
    size_t origTris = sphere->indices.size() / 3;
    triAsset->setTriangulation(std::move(sphere));
    database.getProject().addAsset(triAsset);

    CADacomb::GUID      pctGuid = CADacomb::GUID::random();
    SimplifyMeshCommand pctCmd;
    pctCmd.setInput(Polyglot::Node({
      {           "assetGuid", triAsset->getId().toString() },
      {     "resultAssetGuid",           pctGuid.toString() },
      {                "mode",                    "Percent" },
      {       "targetPercent",                         50.0 },
      { "targetTriangleCount",                            0 },
      {        "deleteOrigin",                        false }
    }));

    REQUIRE_NOTHROW(pctCmd.execute(database));
    auto pctAsset = std::dynamic_pointer_cast<TriangulationAsset>(database.getProject().getAsset(pctGuid));
    REQUIRE(pctAsset != nullptr);
    CHECK(pctAsset->getTriangulation().indices.size() / 3 <= origTris / 2 + 2);

    CADacomb::GUID      createdGuid = CADacomb::GUID::random();
    SimplifyMeshCommand countCmd;
    countCmd.setInput(Polyglot::Node({
      {           "assetGuid", triAsset->getId().toString() },
      {     "resultAssetGuid",       createdGuid.toString() },
      {                "mode",              "TriangleCount" },
      {       "targetPercent",                          0.0 },
      { "targetTriangleCount",                           60 },
      {        "deleteOrigin",                        false }
    }));

    REQUIRE_NOTHROW(countCmd.execute(database));
    auto countAsset = std::dynamic_pointer_cast<TriangulationAsset>(database.getProject().getAsset(createdGuid));
    REQUIRE(countAsset != nullptr);
    CHECK(countAsset->getTriangulation().indices.size() / 3 <= 60);
    countCmd.undo(database);
    CHECK(database.getProject().getAsset(createdGuid) == nullptr);
    countCmd.redo(database);
    CHECK(database.getProject().getAsset(createdGuid) != nullptr);
}
#endif
