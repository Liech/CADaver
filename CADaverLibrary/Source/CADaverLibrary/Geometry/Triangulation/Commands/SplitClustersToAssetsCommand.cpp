#include "Geometry/Triangulation/Commands/SplitClustersToAssetsCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <map>
#include <unordered_map>

SplitClustersToAssetsCommand::SplitClustersToAssetsCommand() {}

SplitClustersToAssetsCommand::~SplitClustersToAssetsCommand() {}

std::string SplitClustersToAssetsCommand::getType() const
{
    return "SplitClustersToAssets";
}

int SplitClustersToAssetsCommand::getVersion() const
{
    return 1;
}

std::string SplitClustersToAssetsCommand::getDescription() const
{
    return "Command: SplitClustersToAssets\n"
           "Version: 1\n"
           "Purpose: Splits a TriangulationAsset's FaceValuesComponent clustering into separate TriangulationAssets.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SplitClustersToAssets\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"componentGuid\": <string> (optional, defaults to first FaceValuesComponent on the asset)\n"
           "}\n\n"
           "Output (JSON):\n"
           "{\n"
           "  \"type\": \"SplitClustersToAssets\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"componentGuid\": <string>,\n"
           "  \"createdAssetGuids\": [ <string> ],\n"
           "  \"createdCount\": <integer>\n"
           "}";
}

std::vector<AssetAccessRequest> SplitClustersToAssetsCommand::getRequiredAssets(const Database& database) const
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

void SplitClustersToAssetsCommand::setInput(const Polyglot::Node& node)
{
    assetGuid     = CADacomb::GUID(node["assetGuid"].asString());
    componentGuid = CADacomb::GUID(node["componentGuid"].asString());
    resultAssetGuids.clear();
    const std::vector<Polyglot::Node>& guidNodes = node["resultAssetGuids"].asArray();
    resultAssetGuids.reserve(guidNodes.size());
    for (const Polyglot::Node& guidNode : guidNodes)
    {
        resultAssetGuids.emplace_back(guidNode.asString());
    }
}

void SplitClustersToAssetsCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(2, "Splitting clusters into assets");

    Project&               project = database.getProject();
    std::shared_ptr<Asset> asset   = project.getAsset(assetGuid);
    if (!asset)
    {
        throw std::runtime_error("AssetNotFound: Asset not found: " + assetGuid.toString());
    }

    std::shared_ptr<TriangulationAsset> triAsset = std::dynamic_pointer_cast<TriangulationAsset>(asset);
    if (!triAsset)
    {
        throw std::runtime_error("IncompatibleAsset: Asset is not a TriangulationAsset: " + assetGuid.toString());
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
        throw std::runtime_error("ComponentNotFound: FaceValuesResource not found for asset: " + assetGuid.toString());
    }

    const CADacomb::Triangulation& tri              = triAsset->getTriangulation();
    const std::vector<uint32_t>&   faceValueIndices = faceValues->getFaceValueIndices();
    size_t                         numTriangles     = tri.indices.size() / 3;
    if (faceValueIndices.size() != numTriangles)
    {
        throw std::runtime_error("InvalidClustering: FaceValuesComponent face count does not match triangulation");
    }

    std::map<uint32_t, std::vector<size_t>> clustersById;
    {
        CADacomb::ProgressBar groupBar(numTriangles, "Grouping cluster triangles");
        for (size_t triIdx = 0; triIdx < numTriangles; triIdx++)
        {
            if (groupBar.isCanceled())
            {
                throw std::runtime_error("Canceled: Splitting clusters was canceled");
            }
            clustersById[faceValueIndices[triIdx]].push_back(triIdx);
            groupBar.addProgress(1);
        }
    }
    bar.addProgress(1);

    if (resultAssetGuids.size() != clustersById.size())
    {
        throw std::runtime_error("InvalidResultGuids: Expected " + std::to_string(clustersById.size()) + " resultAssetGuids, got " + std::to_string(resultAssetGuids.size()));
    }

    createdAssets.clear();
    assetTransformation = triAsset->getWorldTransform();
    size_t clusterIndex = 0;

    {
        CADacomb::ProgressBar extractBar(clustersById.size(), "Creating cluster assets");
        for (const auto& [clusterId, triIndices] : clustersById)
        {
            if (extractBar.isCanceled())
            {
                for (const auto& created : createdAssets)
                {
                    project.removeAsset(created->getId());
                }
                createdAssets.clear();
                throw std::runtime_error("Canceled: Splitting clusters was canceled");
            }

            std::unique_ptr<CADacomb::Triangulation> subTri = std::make_unique<CADacomb::Triangulation>();
            std::unordered_map<size_t, size_t>       indexMap;

            for (size_t triIdx : triIndices)
            {
                size_t startOffset = triIdx * 3;
                for (size_t i = 0; i < 3; i++)
                {
                    size_t oldVertexIdx = tri.indices[startOffset + i];
                    auto   it           = indexMap.find(oldVertexIdx);
                    if (it == indexMap.end())
                    {
                        size_t newIdx = subTri->vertices.size();
                        subTri->vertices.push_back(tri.vertices[oldVertexIdx]);
                        indexMap[oldVertexIdx] = newIdx;
                        subTri->indices.push_back(newIdx);
                    }
                    else
                    {
                        subTri->indices.push_back(it->second);
                    }
                }
            }

            std::shared_ptr<TriangulationAsset> newAsset = std::make_shared<TriangulationAsset>();
            newAsset->setId(resultAssetGuids[clusterIndex++]);
            newAsset->setName(triAsset->getName() + "_" + std::to_string(clusterId));
            newAsset->setTriangulation(std::move(subTri));
            project.addAsset(newAsset);
            project.setAssetTransformation(newAsset->getId(), assetTransformation);

            createdAssets.push_back(std::move(newAsset));
            extractBar.addProgress(1);
        }
    }
    bar.addProgress(1);
}

bool SplitClustersToAssetsCommand::isUndoable() const
{
    return true;
}

void SplitClustersToAssetsCommand::undo(Database& database)
{
    Project& project = database.getProject();
    for (const auto& created : createdAssets)
    {
        if (created)
        {
            project.removeAsset(created->getId());
        }
    }
}

void SplitClustersToAssetsCommand::redo(Database& database)
{
    Project& project = database.getProject();
    for (const auto& created : createdAssets)
    {
        if (created)
        {
            project.addAsset(created);
            project.setAssetTransformation(created->getId(), assetTransformation);
        }
    }
}

size_t SplitClustersToAssetsCommand::getUndoSize() const
{
    size_t total = sizeof(*this);
    for (const auto& created : createdAssets)
    {
        if (created)
        {
            total += created->getSizeInBytes();
        }
    }
    return total;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SplitClustersToAssetsCommand/SplitsTwoClustersIntoSeparateAssets")
{
    Database                                 db;
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0), glm::dvec3(5.0, 0.0, 0.0), glm::dvec3(6.0, 0.0, 0.0), glm::dvec3(5.0, 1.0, 0.0) };
    tri->indices  = { 0, 1, 2, 3, 4, 5 };

    auto triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setName("TwoTris");
    triAsset->setTriangulation(std::move(tri));
    db.getProject().addAsset(triAsset);

    auto comp = std::make_shared<FaceValuesResource>();
    comp->setValues({ { { "cluster", 0 } }, { { "cluster", 1 } } });
    comp->setFaceValueIndices({ 0, 1 });
    db.getProject().addAsset(comp);
    db.getProject().linkResource(triAsset->getId(), comp->getId(), "FaceValues");
    CADacomb::GUID compGuid = comp->getId();

    CADacomb::GUID               out0 = CADacomb::GUID::random();
    CADacomb::GUID               out1 = CADacomb::GUID::random();
    SplitClustersToAssetsCommand cmd;
    cmd.setInput({
      {             "type",                                         "SplitClustersToAssets" },
      {          "version",                                                               1 },
      {        "assetGuid",                                    triAsset->getId().toString() },
      {    "componentGuid",                                             compGuid.toString() },
      { "resultAssetGuids", std::vector<Polyglot::Node>{ out0.toString(), out1.toString() } }
    });

    REQUIRE_NOTHROW(cmd.execute(db));
    CHECK(db.getProject().getAssets().size() == 4);

    auto firstSplit = std::dynamic_pointer_cast<TriangulationAsset>(db.getProject().getAsset(out0));
    REQUIRE(firstSplit != nullptr);
    CHECK(firstSplit->getTriangulation().vertices.size() == 3);
    CHECK(firstSplit->getTriangulation().indices.size() == 3);

    cmd.undo(db);
    CHECK(db.getProject().getAssets().size() == 2);

    cmd.redo(db);
    CHECK(db.getProject().getAssets().size() == 4);
}

TEST_CASE("SplitClustersToAssetsCommand/UsesFirstFaceValuesComponentWhenOmitted")
{
    Database                                 db;
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>();
    tri->vertices                                = { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0) };
    tri->indices                                 = { 0, 1, 2 };

    auto triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setName("SingleTri");
    triAsset->setTriangulation(std::move(tri));
    db.getProject().addAsset(triAsset);

    auto comp = std::make_shared<FaceValuesResource>();
    comp->setValues({ { { "cluster", 0 } } });
    comp->setFaceValueIndices({ 0 });
    db.getProject().addAsset(comp);
    db.getProject().linkResource(triAsset->getId(), comp->getId(), "FaceValues");

    CADacomb::GUID               out0 = CADacomb::GUID::random();
    SplitClustersToAssetsCommand cmd;
    cmd.setInput({
      {             "type",                        "SplitClustersToAssets" },
      {          "version",                                              1 },
      {        "assetGuid",                   triAsset->getId().toString() },
      {    "componentGuid",                                             "" },
      { "resultAssetGuids", std::vector<Polyglot::Node>{ out0.toString() } }
    });

    REQUIRE_NOTHROW(cmd.execute(db));
    CHECK(db.getProject().getAssets().size() == 3);
    CHECK(db.getProject().hasAsset(out0));
}
#endif
