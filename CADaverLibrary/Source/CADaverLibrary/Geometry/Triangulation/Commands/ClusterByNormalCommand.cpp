#include "Geometry/Triangulation/Commands/ClusterByNormalCommand.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADacomb/Geometry/Triangle/Clustering.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "Core/Database/Database.h"
#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <cmath>
#include <glm/trigonometric.hpp>
#include <stdexcept>

ClusterByNormalCommand::ClusterByNormalCommand() {}

ClusterByNormalCommand::~ClusterByNormalCommand() {}

std::string ClusterByNormalCommand::getType() const
{
    return "ClusterByNormal";
}

int ClusterByNormalCommand::getVersion() const
{
    return 1;
}

std::string ClusterByNormalCommand::getDescription() const
{
    return "Command: ClusterByNormal\n"
           "Version: 1\n"
           "Purpose: Clusters faces of a Triangulation asset by optional neighbor and overall normal angle thresholds and attaches a FaceValuesComponent.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ClusterByNormal\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"resultAssetGuid\": <string>,\n"
           "  \"neighborThresholdActive\": <bool> (optional, default true),\n"
           "  \"neighborThreshold\": <number> (optional, default 35.0),\n"
           "  \"overallThresholdActive\": <bool> (optional, default false),\n"
           "  \"overallThreshold\": <number> (optional, default 45.0),\n"
           "  \"withoutHoles\": <bool> (optional, default false),\n"
           "  \"name\": <string> (optional, default \"Normal Clusters\")\n"
           "}\n\n"
           "Output (JSON):\n"
           "{\n"
           "  \"type\": \"ClusterByNormal\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"componentGuid\": <string>,\n"
           "  \"clusterCount\": <integer>\n"
           "}";
}

std::vector<AssetAccessRequest> ClusterByNormalCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(assetGuid, AssetAccessMode::SharedRead) };
}

void ClusterByNormalCommand::setInput(const Polyglot::Node& node)
{
    assetGuid               = CADacomb::GUID(node["assetGuid"].asString());
    resultAssetGuid         = CADacomb::GUID(node["resultAssetGuid"].asString());
    neighborThresholdActive = node["neighborThresholdActive"].asBool();
    neighborThreshold       = node["neighborThreshold"].asDouble();
    overallThresholdActive  = node["overallThresholdActive"].asBool();
    overallThreshold        = node["overallThreshold"].asDouble();
    withoutHoles            = node["withoutHoles"].asBool();
    componentName           = node["name"].asString();
}

void ClusterByNormalCommand::execute(Database& database)
{
    CADacomb::ProgressBar bar(2, "Clustering faces by normal");

    Project&               project = database.getProject();
    std::shared_ptr<Asset> asset   = project.getAsset(assetGuid);
    if (!asset)
    {
        throw std::runtime_error(std::string("AssetNotFound") + ": " + ("Asset not found: " + assetGuid.toString()));
    }

    std::shared_ptr<TriangulationAsset> triAsset = std::dynamic_pointer_cast<TriangulationAsset>(asset);
    if (!triAsset)
    {
        throw std::runtime_error(std::string("InvalidAssetType") + ": " + ("Asset is not a TriangulationAsset: " + assetGuid.toString()));
    }

    const CADacomb::Triangulation& tri                  = triAsset->getTriangulation();
    double                         neighborDotThreshold = std::cos(glm::radians(neighborThreshold));
    double                         overallDotThreshold  = std::cos(glm::radians(overallThreshold));

    size_t            numTriangles = tri.indices.size() / 3;
    std::vector<bool> inCluster(numTriangles, false);
    glm::dvec3        seedNormal(0.0);

    auto growFunction = [neighborActive = neighborThresholdActive, overallActive = overallThresholdActive, neighborDotThreshold, overallDotThreshold, &inCluster, &seedNormal](
                          size_t currentIndex, size_t candidateIndex, const CADacomb::Triangulation& mesh) -> bool
    {
        if (!inCluster[currentIndex])
        {
            inCluster[currentIndex] = true;
            seedNormal              = mesh.getFaceNormal(currentIndex);
        }

        glm::dvec3 candidateNormal = mesh.getFaceNormal(candidateIndex);

        if (neighborActive)
        {
            glm::dvec3 currentNormal = mesh.getFaceNormal(currentIndex);
            if (glm::dot(currentNormal, candidateNormal) <= neighborDotThreshold)
            {
                return false;
            }
        }

        if (overallActive)
        {
            if (glm::dot(seedNormal, candidateNormal) <= overallDotThreshold)
            {
                return false;
            }
        }

        inCluster[candidateIndex] = true;
        return true;
    };

    std::vector<std::vector<size_t>> clusters;
    try
    {
        if (withoutHoles)
        {
            clusters = CADacomb::Clustering::clusterWithoutHoles(tri, growFunction);
        }
        else
        {
            clusters = CADacomb::Clustering::cluster(tri, growFunction);
        }
    }
    catch (const std::runtime_error& error)
    {
        throw std::runtime_error(std::string("UnhealthyMesh") + ": " + (error.what()));
    }

    if (bar.isCanceled())
    {
        throw std::runtime_error(std::string("Canceled") + ": " + ("Normal clustering was canceled"));
    }
    bar.addProgress(1);

    std::vector<nlohmann::json> values;
    values.reserve(clusters.size());

    std::vector<uint32_t> faceValueIndices(tri.indices.size() / 3, 0);
    {
        CADacomb::ProgressBar assignBar(clusters.size(), "Assigning cluster values");
        for (size_t i = 0; i < clusters.size(); i++)
        {
            if (assignBar.isCanceled())
            {
                throw std::runtime_error(std::string("Canceled") + ": " + ("Normal clustering was canceled"));
            }
            values.push_back({
              {   "cluster",                  static_cast<int>(i) },
              { "faceCount", static_cast<int>(clusters[i].size()) }
            });

            for (size_t faceIndex : clusters[i])
            {
                faceValueIndices[faceIndex] = static_cast<uint32_t>(i);
            }
            assignBar.addProgress(1);
        }
    }
    bar.addProgress(1);

    nlohmann::json metadata = {
        { "neighborThresholdActive",           neighborThresholdActive },
        {       "neighborThreshold",                 neighborThreshold },
        {  "overallThresholdActive",            overallThresholdActive },
        {        "overallThreshold",                  overallThreshold },
        {            "withoutHoles",                      withoutHoles },
        {            "clusterCount", static_cast<int>(clusters.size()) }
    };

    addedResource = std::make_shared<FaceValuesResource>();
    addedResource->setId(resultAssetGuid);
    addedResource->setName(componentName);
    addedResource->setValues(values);
    addedResource->setFaceValueIndices(faceValueIndices);
    addedResource->setMetadata(metadata);
    addedResource->setLuaScript(FaceValuesResource::getDefaultLuaScript());

    addedResourceGuid = addedResource->getId();

    project.addAsset(addedResource);
    project.linkResource(assetGuid, addedResourceGuid, "FaceValues");

    return;
}

bool ClusterByNormalCommand::isUndoable() const
{
    return true;
}

void ClusterByNormalCommand::undo(Database& database)
{
    database.getProject().removeAsset(addedResourceGuid);
}

void ClusterByNormalCommand::redo(Database& database)
{
    Project& project = database.getProject();
    if (project.hasAsset(assetGuid) && addedResource)
    {
        project.addAsset(addedResource);
        project.linkResource(assetGuid, addedResourceGuid, "FaceValues");
    }
}

size_t ClusterByNormalCommand::getUndoSize() const
{
    if (addedResource)
    {
        return sizeof(*this) + addedResource->getSizeInBytes();
    }
    return sizeof(*this);
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ClusterByNormalCommand/SplitsPerpendicularFaces")
{
    Database                                 db;
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>();
    tri->vertices                                = { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0), glm::dvec3(1.0, 1.0, 0.0), glm::dvec3(0.0, 1.0, 0.0), glm::dvec3(1.0, 0.0, 1.0) };
    tri->indices                                 = { 0, 1, 2, 0, 2, 3, 1, 4, 2 };

    std::shared_ptr<TriangulationAsset> triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setTriangulation(std::move(tri));
    triAsset->setName("LShape");
    db.getProject().addAsset(triAsset);

    ClusterByNormalCommand cmd;
    Polyglot::Node         input = {
        {                    "type",                   "ClusterByNormal" },
        {                 "version",                                   1 },
        {               "assetGuid",        triAsset->getId().toString() },
        {         "resultAssetGuid", CADacomb::GUID::random().toString() },
        { "neighborThresholdActive",                                true },
        {       "neighborThreshold",                                10.0 },
        {  "overallThresholdActive",                               false },
        {        "overallThreshold",                                45.0 },
        {            "withoutHoles",                               false },
        {                    "name",                   "Normal Clusters" }
    };
    cmd.setInput(input);

    REQUIRE_NOTHROW(cmd.execute(db));
    auto faceValues = std::dynamic_pointer_cast<FaceValuesResource>(db.getProject().getLinkedAsset(triAsset->getId(), "FaceValues"));
    REQUIRE(faceValues != nullptr);
    CHECK(faceValues->getValues().size() == 2);

    cmd.undo(db);
    CHECK(db.getProject().getLinkedAsset(triAsset->getId(), "FaceValues") == nullptr);

    cmd.redo(db);
    CHECK(db.getProject().getLinkedAsset(triAsset->getId(), "FaceValues") != nullptr);
}

TEST_CASE("ClusterByNormalCommand/WithoutHolesSplitsHoledMesh")
{
    Database                                 db;
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>();
    for (int y = 0; y < 4; y++)
    {
        for (int x = 0; x < 4; x++)
        {
            tri->vertices.push_back(glm::dvec3(x, y, 0.0));
        }
    }
    for (int y = 0; y < 3; y++)
    {
        for (int x = 0; x < 3; x++)
        {
            if (x == 1 && y == 1)
            {
                continue;
            }
            size_t a = y * 4 + x;
            size_t b = y * 4 + x + 1;
            size_t c = (y + 1) * 4 + x + 1;
            size_t d = (y + 1) * 4 + x;
            tri->indices.insert(tri->indices.end(), { a, b, c, a, c, d });
        }
    }

    std::shared_ptr<TriangulationAsset> triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setTriangulation(std::move(tri));
    triAsset->setName("HoledGrid");
    db.getProject().addAsset(triAsset);

    ClusterByNormalCommand cmd;
    Polyglot::Node         input = {
        {                    "type",                   "ClusterByNormal" },
        {                 "version",                                   1 },
        {               "assetGuid",        triAsset->getId().toString() },
        {         "resultAssetGuid", CADacomb::GUID::random().toString() },
        { "neighborThresholdActive",                                true },
        {       "neighborThreshold",                                30.0 },
        {  "overallThresholdActive",                               false },
        {        "overallThreshold",                                45.0 },
        {            "withoutHoles",                                true },
        {                    "name",                   "Normal Clusters" }
    };
    cmd.setInput(input);

    REQUIRE_NOTHROW(cmd.execute(db));
    auto faceValues = std::dynamic_pointer_cast<FaceValuesResource>(db.getProject().getLinkedAsset(triAsset->getId(), "FaceValues"));
    REQUIRE(faceValues != nullptr);
    CHECK(faceValues->getValues().size() >= 2);
}

TEST_CASE("ClusterByNormalCommand/OverallThresholdSplitsGentleCurve")
{
    Database                                 db;
    std::unique_ptr<CADacomb::Triangulation> tri = std::make_unique<CADacomb::Triangulation>();

    glm::dvec3 pos(0.0, 0.0, 0.0);
    tri->vertices.push_back(pos);
    tri->vertices.push_back(pos + glm::dvec3(0.0, 1.0, 0.0));

    for (int k = 0; k < 4; k++)
    {
        double angleRad = glm::radians(static_cast<double>(k) * 20.0);
        pos += glm::dvec3(std::cos(angleRad), 0.0, std::sin(angleRad));
        tri->vertices.push_back(pos);
        tri->vertices.push_back(pos + glm::dvec3(0.0, 1.0, 0.0));

        size_t b0 = static_cast<size_t>(k) * 2;
        size_t t0 = b0 + 1;
        size_t b1 = b0 + 2;
        size_t t1 = b0 + 3;
        tri->indices.insert(tri->indices.end(), { b0, b1, t1, b0, t1, t0 });
    }

    std::shared_ptr<TriangulationAsset> triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setTriangulation(std::move(tri));
    triAsset->setName("CurvedRibbon");
    db.getProject().addAsset(triAsset);

    CADacomb::GUID         neighborGuid = CADacomb::GUID::random();
    ClusterByNormalCommand neighborOnlyCmd;
    neighborOnlyCmd.setInput({
      {                    "type",            "ClusterByNormal" },
      {                 "version",                            1 },
      {               "assetGuid", triAsset->getId().toString() },
      {         "resultAssetGuid",      neighborGuid.toString() },
      { "neighborThresholdActive",                         true },
      {       "neighborThreshold",                         25.0 },
      {  "overallThresholdActive",                        false },
      {        "overallThreshold",                         45.0 },
      {            "withoutHoles",                        false },
      {                    "name",            "Normal Clusters" }
    });
    REQUIRE_NOTHROW(neighborOnlyCmd.execute(db));
    auto neighborResult = std::dynamic_pointer_cast<FaceValuesResource>(db.getProject().getAsset(neighborGuid));
    REQUIRE(neighborResult != nullptr);
    CHECK(neighborResult->getValues().size() == 1);

    CADacomb::GUID         twoStepGuid = CADacomb::GUID::random();
    ClusterByNormalCommand twoStepCmd;
    twoStepCmd.setInput({
      {                    "type",            "ClusterByNormal" },
      {                 "version",                            1 },
      {               "assetGuid", triAsset->getId().toString() },
      {         "resultAssetGuid",       twoStepGuid.toString() },
      { "neighborThresholdActive",                         true },
      {       "neighborThreshold",                         25.0 },
      {  "overallThresholdActive",                         true },
      {        "overallThreshold",                         30.0 },
      {            "withoutHoles",                        false },
      {                    "name",            "Normal Clusters" }
    });
    REQUIRE_NOTHROW(twoStepCmd.execute(db));
    auto twoStepResult = std::dynamic_pointer_cast<FaceValuesResource>(db.getProject().getAsset(twoStepGuid));
    REQUIRE(twoStepResult != nullptr);
    CHECK(twoStepResult->getValues().size() == 2);

    CADacomb::GUID         disabledGuid = CADacomb::GUID::random();
    ClusterByNormalCommand disabledCmd;
    disabledCmd.setInput({
      {                    "type",            "ClusterByNormal" },
      {                 "version",                            1 },
      {               "assetGuid", triAsset->getId().toString() },
      {         "resultAssetGuid",      disabledGuid.toString() },
      { "neighborThresholdActive",                        false },
      {       "neighborThreshold",                          1.0 },
      {  "overallThresholdActive",                        false },
      {        "overallThreshold",                          1.0 },
      {            "withoutHoles",                        false },
      {                    "name",            "Normal Clusters" }
    });
    REQUIRE_NOTHROW(disabledCmd.execute(db));
    auto disabledResult = std::dynamic_pointer_cast<FaceValuesResource>(db.getProject().getAsset(disabledGuid));
    REQUIRE(disabledResult != nullptr);
    CHECK(disabledResult->getValues().size() == 1);
}
#endif
