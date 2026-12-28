#include "Geometry/Conversion/Commands/ConvertClusteringToCadCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/CAD/Conversion/ClusterToCadConverter.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <map>

ConvertClusteringToCadCommand::ConvertClusteringToCadCommand() {}

ConvertClusteringToCadCommand::~ConvertClusteringToCadCommand() {}

std::string ConvertClusteringToCadCommand::getType() const
{
    return "ConvertClusteringToCad";
}

int ConvertClusteringToCadCommand::getVersion() const
{
    return 1;
}

std::string ConvertClusteringToCadCommand::getDescription() const
{
    return "Command: ConvertClusteringToCad\n"
           "Version: 1\n"
           "Purpose: Converts a TriangulationAsset's FaceValuesComponent clustering into a CadAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertClusteringToCad\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"componentGuid\": <string> (optional, defaults to first FaceValuesComponent on the asset),\n"
           "  \"planarityTolerance\": <number> (optional, default 1e-3),\n"
           "  \"boundarySimplifyTolerance\": <number> (optional, default 1e-4),\n"
           "  \"stitchTolerance\": <number> (optional, default 1e-3),\n"
           "  \"tryMakeSolid\": <bool> (optional, default true)\n"
           "}\n\n"
           "Output (JSON):\n"
           "{\n"
           "  \"type\": \"ConvertClusteringToCad\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"componentGuid\": <string>,\n"
           "  \"createdAssetGuid\": <string>\n"
           "}";
}

bool ConvertClusteringToCadCommand::isReadOnly() const
{
    return false;
}

std::vector<AssetAccessRequest> ConvertClusteringToCadCommand::getRequiredAssets(const Database& database) const
{
    if (!componentGuid.isEmpty())
    {
        return { AssetAccessRequest(assetGuid, AssetAccessMode::SharedRead), AssetAccessRequest(componentGuid, AssetAccessMode::SharedRead) };
    }
    auto linked = database.getProject().getLinkedAsset(assetGuid, "FaceValues");
    if (linked)
    {
        return { AssetAccessRequest(assetGuid, AssetAccessMode::SharedRead), AssetAccessRequest(linked->getId(), AssetAccessMode::SharedRead) };
    }
    return { AssetAccessRequest(assetGuid, AssetAccessMode::SharedRead) };
}

void ConvertClusteringToCadCommand::setInput(const Polyglot::Node& node)
{
    assetGuid                 = CADacomb::GUID(node["assetGuid"].asString());
    resultAssetGuid           = CADacomb::GUID(node["resultAssetGuid"].asString());
    componentGuid             = CADacomb::GUID(node["componentGuid"].asString());
    planarityTolerance        = node["planarityTolerance"].asDouble();
    boundarySimplifyTolerance = node["boundarySimplifyTolerance"].asDouble();
    stitchTolerance           = node["stitchTolerance"].asDouble();
    tryMakeSolid              = node["tryMakeSolid"].asBool();
}

Polyglot::Node ConvertClusteringToCadCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(3, "Converting clustering to CAD");

    Project&               project = database.getProject();
    std::shared_ptr<Asset> asset   = project.getAsset(assetGuid);
    if (!asset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    std::shared_ptr<TriangulationAsset> triAsset = std::dynamic_pointer_cast<TriangulationAsset>(asset);
    if (!triAsset)
    {
        return createErrorResponse("IncompatibleAsset", "Asset is not a TriangulationAsset: " + assetGuid.toString());
    }

    std::shared_ptr<FaceValuesResource> faceValues;
    if (componentGuid.isEmpty())
    {
        faceValues = std::dynamic_pointer_cast<FaceValuesResource>(project.getLinkedAsset(assetGuid, "FaceValues"));
        if (faceValues)
        {
            componentGuid = faceValues->getId();
        }
    }
    else
    {
        faceValues = std::dynamic_pointer_cast<FaceValuesResource>(project.getAsset(componentGuid));
    }

    if (!faceValues)
    {
        return createErrorResponse("ComponentNotFound", "FaceValuesResource not found for asset: " + assetGuid.toString());
    }

    const CADacomb::Triangulation& tri              = triAsset->getTriangulation();
    const std::vector<uint32_t>&   faceValueIndices = faceValues->getFaceValueIndices();
    size_t                         numTriangles     = tri.indices.size() / 3;
    if (faceValueIndices.size() != numTriangles)
    {
        return createErrorResponse("InvalidClustering", "FaceValuesComponent face count does not match triangulation");
    }

    std::map<uint32_t, std::vector<size_t>> clustersById;
    for (size_t triIdx = 0; triIdx < numTriangles; triIdx++)
    {
        clustersById[faceValueIndices[triIdx]].push_back(triIdx);
    }

    std::vector<std::vector<size_t>> clusters;
    clusters.reserve(clustersById.size());
    for (const auto& [clusterId, triIndices] : clustersById)
    {
        clusters.push_back(triIndices);
    }
    bar.addProgress(1);

    if (bar.isCanceled())
    {
        return createErrorResponse("Canceled", "Converting clustering to CAD was canceled");
    }

    CADacomb::CAD::KernelSm               kernel;
    CADacomb::CAD::ClusterToCadConverter  converter;
    std::unique_ptr<CADacomb::CAD::Shape> shape = converter.convert(kernel, tri, clusters, planarityTolerance, boundarySimplifyTolerance, stitchTolerance, tryMakeSolid);
    bar.addProgress(1);

    assetTransformation = triAsset->getWorldTransform();

    createdAsset = std::make_shared<CadAsset>();
    createdAsset->setId(resultAssetGuid);
    createdAsset->setName(triAsset->getName() + "_CAD");
    createdAsset->setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(shape)));
    project.addAsset(createdAsset);
    project.setAssetTransformation(createdAsset->getId(), assetTransformation);
    bar.addProgress(1);

    return createResponse({
      {        "assetGuid",             assetGuid.toString() },
      {    "componentGuid",         componentGuid.toString() },
      { "createdAssetGuid", createdAsset->getId().toString() }
    });
}

bool ConvertClusteringToCadCommand::isUndoable() const
{
    return true;
}

void ConvertClusteringToCadCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void ConvertClusteringToCadCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        database.getProject().setAssetTransformation(createdAsset->getId(), assetTransformation);
    }
}

size_t ConvertClusteringToCadCommand::getUndoSize() const
{
    return createdAsset ? createdAsset->getSizeInBytes() : 0;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/Triangle/BaseShapeGenerator.h"
#include "CADacomb/Geometry/Triangle/Clustering.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("ConvertClusteringToCadCommand/BoxToCadAsset")
{
    Database db;

    auto tri      = std::make_unique<CADacomb::Triangulation>(CADacomb::BaseShapeGenerator::cube());
    auto triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setName("Box");
    triAsset->setTriangulation(std::move(tri));

    std::vector<std::vector<size_t>> clusters = CADacomb::Clustering::clusterByNormal(triAsset->getTriangulation(), 0.99);
    REQUIRE(clusters.size() == 6);

    std::vector<uint32_t> faceValueIndices(triAsset->getTriangulation().indices.size() / 3, 0);
    for (size_t c = 0; c < clusters.size(); c++)
    {
        for (size_t triIdx : clusters[c])
        {
            faceValueIndices[triIdx] = static_cast<uint32_t>(c);
        }
    }

    auto comp = std::make_shared<FaceValuesResource>();
    comp->setFaceValueIndices(faceValueIndices);
    db.getProject().addAsset(triAsset);
    db.getProject().addAsset(comp);
    db.getProject().linkResource(triAsset->getId(), comp->getId(), "FaceValues");

    ConvertClusteringToCadCommand cmd;
    cmd.setInput(Polyglot::Node(nlohmann::json{
      {                      "type",            "ConvertClusteringToCad" },
      {                   "version",                                   1 },
      {                 "assetGuid",        triAsset->getId().toString() },
      {           "resultAssetGuid", CADacomb::GUID::random().toString() },
      {             "componentGuid",            comp->getId().toString() },
      {        "planarityTolerance",                                1e-3 },
      { "boundarySimplifyTolerance",                                1e-4 },
      {           "stitchTolerance",                                1e-3 },
      {              "tryMakeSolid",                                true }
    }));

    nlohmann::json res = cmd.execute(db).toJson();
    REQUIRE(res.at("type") == "ConvertClusteringToCad");

    CADacomb::GUID createdGuid(res.at("createdAssetGuid").get<std::string>());
    auto           cadAsset = std::dynamic_pointer_cast<CadAsset>(db.getProject().getAsset(createdGuid));
    REQUIRE(cadAsset != nullptr);
    REQUIRE(cadAsset->getTriangulation().indices.size() >= 36);

    CADacomb::CAD::KernelSm kernel;
    std::string             tempStep = "temp_roundtrip_cube.step";
    kernel.getStepIO().saveStepFile(cadAsset->getCadShape(), tempStep, "cube_roundtrip");
    std::vector<std::unique_ptr<CADacomb::CAD::Shape>> reloaded = kernel.getStepIO().loadStepFile(tempStep);
    std::remove(tempStep.c_str());
    REQUIRE(!reloaded.empty());
    REQUIRE(reloaded[0] != nullptr);

    cmd.undo(db);
    REQUIRE(db.getProject().getAsset(createdGuid) == nullptr);

    cmd.redo(db);
    REQUIRE(db.getProject().getAsset(createdGuid) != nullptr);
}

#include "CADacomb/Geometry/CAD/Interface/Kernel/TessellationOptions.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Solid.h"

TEST_CASE("ConvertClusteringToCadCommand/CylinderToCadAsset")
{
    Database                db;
    CADacomb::CAD::KernelSm kernel;
    auto                    cylSolid = kernel.getShapeBuilder().createCylinder(glm::dvec3(0.0, 0.0, 0.0), 5.0, 10.0);

    CADacomb::CAD::TessellationOptions tessOpts;
    auto                               tri      = kernel.getTessellator().tessellate(*cylSolid, tessOpts);
    auto                               triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setName("Cylinder");
    triAsset->setTriangulation(std::move(tri));

    std::vector<std::vector<size_t>> clusters = CADacomb::Clustering::clusterByNormal(triAsset->getTriangulation(), 0.70);
    REQUIRE(clusters.size() == 3);

    std::vector<uint32_t> faceValueIndices(triAsset->getTriangulation().indices.size() / 3, 0);
    for (size_t c = 0; c < clusters.size(); c++)
    {
        for (size_t triIdx : clusters[c])
        {
            faceValueIndices[triIdx] = static_cast<uint32_t>(c);
        }
    }

    auto comp = std::make_shared<FaceValuesResource>();
    comp->setFaceValueIndices(faceValueIndices);
    db.getProject().addAsset(triAsset);
    db.getProject().addAsset(comp);
    db.getProject().linkResource(triAsset->getId(), comp->getId(), "FaceValues");

    ConvertClusteringToCadCommand cmd;
    cmd.setInput(Polyglot::Node(nlohmann::json{
      {                      "type",            "ConvertClusteringToCad" },
      {                   "version",                                   1 },
      {                 "assetGuid",        triAsset->getId().toString() },
      {           "resultAssetGuid", CADacomb::GUID::random().toString() },
      {             "componentGuid",            comp->getId().toString() },
      {        "planarityTolerance",                                1e-3 },
      { "boundarySimplifyTolerance",                                1e-4 },
      {           "stitchTolerance",                                1e-3 },
      {              "tryMakeSolid",                                true }
    }));

    nlohmann::json res = cmd.execute(db).toJson();
    REQUIRE(res.at("type") == "ConvertClusteringToCad");
}
#endif
