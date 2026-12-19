#include "Core/Snapshot/GetProjectSnapshotCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Core/Snapshot/AssetSnapshot.h"
#include "Core/Snapshot/ConnectionSnapshot.h"
#include "Core/Snapshot/PortSnapshot.h"
#include "Core/Snapshot/ProjectSnapshot.h"

#include <memory>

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

void GetProjectSnapshotCommand::setInput(const Polyglot::Node&) {}

Polyglot::Node GetProjectSnapshotCommand::execute(Database& database)
{
    ProjectSnapshot snapshot;
    snapshot.setCurrentTime(database.getCurrentTime());
    snapshot.setSelectionRevision(database.getSelection().getRevision());
    snapshot.setPreferences(database.getPreferences());

    const Project&                                          project   = database.getProject();
    const Selection&                                        selection = database.getSelection();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph     = project.getSceneGraph().lock();

    if (graph)
    {
        std::shared_ptr<const CADacomb::SceneGraph::SceneNode> rootNode = graph->getRootNode().lock();
        if (rootNode)
        {
            snapshot.setRootNodeId(rootNode->getId());
            for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : rootNode->getPorts())
            {
                if (port)
                {
                    snapshot.addRootPort(PortSnapshot::fromPort(*port));
                }
            }
        }

        for (const std::shared_ptr<CADacomb::SceneGraph::PortConnection>& conn : graph->getConnections())
        {
            if (conn)
            {
                snapshot.addConnection(ConnectionSnapshot::fromConnection(*conn));
            }
        }
    }

    for (const std::shared_ptr<const Asset>& asset : project.getAssets())
    {
        if (!asset)
        {
            continue;
        }

        AssetSnapshot assetSnapshot;
        assetSnapshot.setId(asset->getId());
        assetSnapshot.setName(asset->getName());
        assetSnapshot.setType(asset->getType());
        assetSnapshot.setDescription(asset->getDescription());
        assetSnapshot.setRevision(asset->getRevision());
        assetSnapshot.setSizeInBytes(asset->getSizeInBytes());
        assetSnapshot.setVisible(asset->getVisible());
        assetSnapshot.setSelected(selection.isSelected(asset->getId()));

        if (graph)
        {
            std::shared_ptr<const CADacomb::SceneGraph::SceneNode> node = graph->getNode(asset->getId()).lock();
            if (node)
            {
                for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : node->getPorts())
                {
                    if (port)
                    {
                        assetSnapshot.addPort(PortSnapshot::fromPort(*port));
                    }
                }
            }
        }

        snapshot.addAsset(assetSnapshot);
    }

    return createResponse({
      { "snapshot", snapshot.toNode() }
    });
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Resources/TextNote/TextNoteAsset.h"
#include "Core/Execution/GatedDatabase.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GetProjectSnapshotCommand/CapturesAndDeserializesFullAssetAgnosticState")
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

    ProjectSnapshot snapshot = ProjectSnapshot::fromNode(snapRes["snapshot"]);
    CHECK_FALSE(snapshot.getRootNodeId().isEmpty());
    CHECK_FALSE(snapshot.getRootPorts().empty());
    CHECK(snapshot.getAssets().size() == 2u);

    std::optional<AssetSnapshot> cubeSnap = snapshot.findAsset(cubeId);
    REQUIRE(cubeSnap.has_value());
    CHECK(cubeSnap->getName() == "BoxPart");
    CHECK(cubeSnap->getType() == "Triangulation");
    CHECK_FALSE(cubeSnap->isVisible());
    CHECK(cubeSnap->isSelected());
    CHECK_FALSE(cubeSnap->getPorts().empty());

    std::optional<AssetSnapshot> numSnap = snapshot.findAsset(numId);
    REQUIRE(numSnap.has_value());
    CHECK(numSnap->getName() == "RadiusIn");
    CHECK(numSnap->getType() == "ConstantNumber");
    CHECK(numSnap->isVisible());
    CHECK_FALSE(numSnap->isSelected());

    CHECK(snapshot.getAssetsByType("Triangulation").size() == 1u);
    CHECK(snapshot.getSelectedAssets().size() == 1u);

    std::optional<ConnectionSnapshot> cubeParent = snapshot.findParentAttachment(cubeId);
    REQUIRE(cubeParent.has_value());
    CHECK(cubeParent->getParentNodeId() == snapshot.getRootNodeId());
    CHECK(cubeParent->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach);
}
#endif
