#include "Workspace/SceneGraph/Queries/CanConnectPortsCommand.h"

#include "CADacomb/Scene/Asset/Asset.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"

CanConnectPortsCommand::CanConnectPortsCommand() {}

CanConnectPortsCommand::~CanConnectPortsCommand() {}

std::string CanConnectPortsCommand::getType() const
{
    return "CanConnectPorts";
}

int CanConnectPortsCommand::getVersion() const
{
    return 1;
}

std::string CanConnectPortsCommand::getDescription() const
{
    return "Command: CanConnectPorts\n"
           "Version: 1\n"
           "Purpose: Checks whether a PortConnection between two ports is valid in the SceneGraph.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CanConnectPorts\",\n"
           "  \"version\": 1,\n"
           "  \"mode\": \"Attach\" | \"Link\",\n"
           "  \"parent\": <string>,\n"
           "  \"parentPort\": <string>,\n"
           "  \"child\": <string>,\n"
           "  \"childPort\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CanConnectPorts\",\n"
           "  \"version\": 1,\n"
           "  \"canConnect\": <bool>\n"
           "}";
}

bool CanConnectPortsCommand::isReadOnly() const
{
    return true;
}

void CanConnectPortsCommand::setInput(const Polyglot::Node& input)
{
    mode       = CADacomb::SceneGraph::connectionModeFromString(input["mode"].asString());
    parent     = CADacomb::GUID(input["parent"].asString());
    parentPort = CADacomb::GUID(input["parentPort"].asString());
    child      = CADacomb::GUID(input["child"].asString());
    childPort  = CADacomb::GUID(input["childPort"].asString());
}

Polyglot::Node CanConnectPortsCommand::execute(Database& database)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph       = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::Scene::Asset>           parentAsset = graph->getAssets().getAsset(parent).lock();
    std::shared_ptr<const CADacomb::Scene::Asset>           childAsset  = graph->getAssets().getAsset(child).lock();
    if (!parentAsset || !childAsset)
    {
        return createResponse({
          { "canConnect", false }
        });
    }

    std::shared_ptr<const CADacomb::SceneGraph::Port> parentPortPtr = parentAsset->getPort(parentPort).lock();
    std::shared_ptr<const CADacomb::SceneGraph::Port> childPortPtr  = childAsset->getPort(childPort).lock();
    if (!parentPortPtr || !childPortPtr)
    {
        return createResponse({
          { "canConnect", false }
        });
    }

    CADacomb::SceneGraph::PortConnection candidate;
    candidate.setMode(mode);
    candidate.setParentNodeId(parent);
    candidate.setParentPortId(parentPort);
    candidate.setParentParameters(parentPortPtr->getDefaultParameters());
    candidate.setChildNodeId(child);
    candidate.setChildPortId(childPort);
    candidate.setChildParameters(childPortPtr->getDefaultParameters());

    bool valid = graph->canConnect(candidate);
    return createResponse({
      { "canConnect", valid }
    });
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("CanConnectPortsCommand/ValidatesAttachedAndFreeNode")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    std::shared_ptr<CADacomb::SceneGraph::SceneGraph>           graph            = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::Scene::Asset>               root             = graph->getAssets().getAsset(database.getProject().getRootAssetId()).lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> parentAttachment = graph->getParentAttachment(asset->getId()).lock();

    CanConnectPortsCommand alreadyAttached;
    alreadyAttached.setInput(Polyglot::Node({
      {       "mode",                                 "Attach" },
      {     "parent",                 root->getId().toString() },
      { "parentPort",  root->getPorts()[0]->getId().toString() },
      {      "child",                asset->getId().toString() },
      {  "childPort", asset->getPorts()[0]->getId().toString() }
    }));
    CHECK_FALSE(alreadyAttached.execute(database)["canConnect"].asBool());

    REQUIRE(graph->disconnect(parentAttachment->getId()));

    CanConnectPortsCommand freeNode;
    freeNode.setInput(Polyglot::Node({
      {       "mode",                                 "Attach" },
      {     "parent",                 root->getId().toString() },
      { "parentPort",  root->getPorts()[0]->getId().toString() },
      {      "child",                asset->getId().toString() },
      {  "childPort", asset->getPorts()[0]->getId().toString() }
    }));
    CHECK(freeNode.execute(database)["canConnect"].asBool());
}
#endif
