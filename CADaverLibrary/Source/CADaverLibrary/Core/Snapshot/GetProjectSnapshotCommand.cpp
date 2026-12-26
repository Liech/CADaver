#include "Core/Snapshot/GetProjectSnapshotCommand.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/PortGender.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>

GetProjectSnapshotCommand::GetProjectSnapshotCommand() {}

GetProjectSnapshotCommand::~GetProjectSnapshotCommand() {}

std::string GetProjectSnapshotCommand::getType() const
{
    return "GetProjectSnapshot";
}

int GetProjectSnapshotCommand::getVersion() const
{
    return 1;
}

std::string GetProjectSnapshotCommand::getDescription() const
{
    return "Command: GetProjectSnapshot\n"
           "Version: 1\n"
           "Purpose: Returns an asset-agnostic snapshot of the entire project (root node & ports, assets with ports/visibility/selection/revisions, connections, and timeline) in a single "
           "roundtrip.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetProjectSnapshot\",\n"
           "  \"version\": 1\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetProjectSnapshot\",\n"
           "  \"version\": 1,\n"
           "  \"snapshot\": { \"rootNodeId\": <string>, \"rootPorts\": [...], \"assets\": [...], \"connections\": [...], \"currentTime\": <double>, \"preferences\": <object> }\n"
           "}";
}

bool GetProjectSnapshotCommand::isReadOnly() const
{
    return true;
}

void GetProjectSnapshotCommand::setInput(const Polyglot::Node&) {}

Polyglot::Node GetProjectSnapshotCommand::execute(Database& database)
{
    const size_t maxNodeCount  = static_cast<size_t>(std::numeric_limits<int64_t>::max());
    auto         serializePort = [maxNodeCount](const CADacomb::SceneGraph::Port& port) -> Polyglot::Node
    {
        return Polyglot::Node({
          { "id", port.getId().toString() },
          { "name", port.getName() },
          { "className", port.getClassName() },
          { "type", port.getType() },
          { "gender", CADacomb::SceneGraph::toString(port.getGender()) },
          { "maxAttachments", std::min<size_t>(port.getMaxAttachments(), maxNodeCount) },
          { "maxLinks", std::min<size_t>(port.getMaxLinks(), maxNodeCount) },
          { "isRoadblock", port.isRoadblock() }
        });
    };

    const Project&                                          project   = database.getProject();
    const Selection&                                        selection = database.getSelection();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph     = project.getSceneGraph().lock();

    CADacomb::GUID              rootNodeId;
    std::vector<Polyglot::Node> rootPortsArray;
    std::vector<Polyglot::Node> connsArray;

    if (graph)
    {
        std::shared_ptr<const CADacomb::Scene::Asset> rootAsset = graph->getAssets().getAsset(project.getRootAssetId()).lock();
        if (rootAsset)
        {
            rootNodeId = rootAsset->getId();
            rootPortsArray.reserve(rootAsset->getPorts().size());
            for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : rootAsset->getPorts())
            {
                if (port)
                {
                    rootPortsArray.push_back(serializePort(*port));
                }
            }
        }

        const std::vector<std::shared_ptr<CADacomb::SceneGraph::PortConnection>>& graphConnections = graph->getConnections();
        connsArray.reserve(graphConnections.size());
        for (const std::shared_ptr<CADacomb::SceneGraph::PortConnection>& conn : graphConnections)
        {
            if (conn)
            {
                connsArray.push_back(Polyglot::Node({
                  {           "id",                        conn->getId().toString() },
                  {         "mode", CADacomb::SceneGraph::toString(conn->getMode()) },
                  { "parentNodeId",              conn->getParentNodeId().toString() },
                  { "parentPortId",              conn->getParentPortId().toString() },
                  {  "childNodeId",               conn->getChildNodeId().toString() },
                  {  "childPortId",               conn->getChildPortId().toString() }
                }));
            }
        }
    }

    std::vector<std::shared_ptr<const Asset>> projectAssets = project.getAssets();
    std::vector<Polyglot::Node>               assetsArray;
    assetsArray.reserve(projectAssets.size());
    for (const std::shared_ptr<const Asset>& asset : projectAssets)
    {
        if (!asset)
        {
            continue;
        }

        std::vector<Polyglot::Node> portsArray;
        portsArray.reserve(asset->getPorts().size());
        for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : asset->getPorts())
        {
            if (port)
            {
                portsArray.push_back(serializePort(*port));
            }
        }

        assetsArray.push_back(Polyglot::Node({
          {          "id",            asset->getId().toString() },
          {        "name",                     asset->getName() },
          {        "type",                     asset->getType() },
          { "description",              asset->getDescription() },
          {    "revision",                 asset->getRevision() },
          { "sizeInBytes",              asset->getSizeInBytes() },
          {     "visible",                  asset->getVisible() },
          {    "selected", selection.isSelected(asset->getId()) },
          {       "ports",                           portsArray }
        }));
    }

    Polyglot::Node snapshotNode({
      {        "rootNodeId",                                       rootNodeId.toString() },
      {         "rootPorts",                                              rootPortsArray },
      {            "assets",                                                 assetsArray },
      {       "connections",                                                  connsArray },
      {       "currentTime",                                   database.getCurrentTime() },
      { "selectionRevision", static_cast<int64_t>(database.getSelection().getRevision()) },
      {       "preferences",                          database.getPreferences().toNode() }
    });

    return createResponse({
      { "snapshot", snapshotNode }
    });
}

#ifdef ISTESTPROJECT
#include "Core/Execution/GatedDatabase.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetProjectSnapshotCommand/CapturesFullAssetAgnosticState")
{
    GatedDatabase gatedDatabase;

    Polyglot::Node cubeRes = gatedDatabase.execute({
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetName",      "BoxPart" }
    });
    REQUIRE(cubeRes["type"].asString() == "GenerateCube");
    CADacomb::GUID cubeId(cubeRes["assetGuid"].asString());

    Polyglot::Node numRes = gatedDatabase.execute({
      {    "type", "CreateConstantNumber" },
      { "version",                      1 },
      {    "name",             "RadiusIn" },
      {   "value",                    1.5 }
    });
    REQUIRE(numRes["type"].asString() == "CreateConstantNumber");
    CADacomb::GUID numId(numRes["asset"].asString());

    REQUIRE(gatedDatabase
              .execute({
                {      "type", "SetAssetVisibility" },
                {   "version",                    1 },
                { "assetGuid",    cubeId.toString() },
                {   "visible",                false },
                { "recursive",                false }
    })["type"]
              .asString() == "SetAssetVisibility");

    REQUIRE(gatedDatabase
              .execute({
                {       "type",     "SelectAsset" },
                {    "version",                 1 },
                {  "assetGuid", cubeId.toString() },
                {       "mode",         "Replace" },
                { "subObjects",           nullptr }
    })["type"]
              .asString() == "SelectAsset");

    size_t         revBefore = gatedDatabase.getStateRevision();
    Polyglot::Node snapRes   = gatedDatabase.execute({
      {    "type", "GetProjectSnapshot" },
      { "version",                    1 }
    });
    REQUIRE(snapRes["type"].asString() == "GetProjectSnapshot");
    CHECK(gatedDatabase.getStateRevision() == revBefore);

    const Polyglot::Node& snapshot = snapRes["snapshot"];
    CHECK_FALSE(snapshot["rootNodeId"].asString().empty());
    CHECK_FALSE(snapshot["rootPorts"].asArray().empty());
    CHECK(snapshot["assets"].asArray().size() == 2u);
    CHECK(snapshot["connections"].asArray().size() == 1u);

    bool foundCube = false;
    bool foundNum  = false;
    for (const Polyglot::Node& asset : snapshot["assets"].asArray())
    {
        if (asset["id"].asString() == cubeId.toString())
        {
            foundCube = true;
            CHECK(asset["name"].asString() == "BoxPart");
            CHECK(asset["type"].asString() == "Triangulation");
            CHECK_FALSE(asset["visible"].asBool());
            CHECK(asset["selected"].asBool());
            CHECK_FALSE(asset["ports"].asArray().empty());
        }
        else if (asset["id"].asString() == numId.toString())
        {
            foundNum = true;
            CHECK(asset["name"].asString() == "RadiusIn");
            CHECK(asset["type"].asString() == "ConstantNumber");
            CHECK(asset["visible"].asBool());
            CHECK_FALSE(asset["selected"].asBool());
        }
    }
    CHECK(foundCube);
    CHECK(foundNum);
}
#endif
