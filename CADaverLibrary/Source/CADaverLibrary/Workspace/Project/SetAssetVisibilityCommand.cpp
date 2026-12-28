#include "Workspace/Project/SetAssetVisibilityCommand.h"

#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"

#include <unordered_set>

SetAssetVisibilityCommand::SetAssetVisibilityCommand() {}

SetAssetVisibilityCommand::~SetAssetVisibilityCommand() {}

std::string SetAssetVisibilityCommand::getType() const
{
    return "SetAssetVisibility";
}

int SetAssetVisibilityCommand::getVersion() const
{
    return 1;
}

std::string SetAssetVisibilityCommand::getDescription() const
{
    return "Command: SetAssetVisibility\n"
           "Version: 1\n"
           "Purpose: Sets the visibility state of an asset and optionally its attached subtree.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SetAssetVisibility\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"visible\": <bool>,\n"
           "  \"recursive\": <bool>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"SetAssetVisibility\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"visible\": <bool>\n"
           "}";
}

bool SetAssetVisibilityCommand::isReadOnly() const
{
    return false;
}

std::vector<AssetAccessRequest> SetAssetVisibilityCommand::getRequiredAssets(const Database& database) const
{
    std::vector<CADacomb::GUID> guids = { assetGuid };
    if (recursive)
    {
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = database.getProject().getSceneGraph().lock();
        if (graph)
        {
            guids = collectSubtree(*graph, assetGuid);
        }
    }
    std::vector<AssetAccessRequest> requests;
    requests.reserve(guids.size());
    for (const CADacomb::GUID& guid : guids)
    {
        requests.emplace_back(guid, AssetAccessMode::ExclusiveWrite);
    }
    return requests;
}

void SetAssetVisibilityCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
    visible   = node["visible"].asBool();
    recursive = node["recursive"].asBool();
}

Polyglot::Node SetAssetVisibilityCommand::execute(Database& database)
{
    std::shared_ptr<Asset> rootAsset = database.getProject().getAsset(assetGuid);
    if (!rootAsset)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    previousVisibilities.clear();
    std::vector<CADacomb::GUID> targets;
    if (recursive)
    {
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = database.getProject().getSceneGraph().lock();
        targets                                                       = collectSubtree(*graph, assetGuid);
    }
    else
    {
        targets.push_back(assetGuid);
    }

    for (const CADacomb::GUID& id : targets)
    {
        std::shared_ptr<Asset> target = database.getProject().getAsset(id);
        if (target)
        {
            previousVisibilities.emplace_back(id, target->getVisible());
            target->setVisible(visible);
        }
    }

    return createResponse({
      { "assetGuid", assetGuid.toString() },
      {   "visible",              visible }
    });
}

bool SetAssetVisibilityCommand::isUndoable() const
{
    return true;
}

void SetAssetVisibilityCommand::undo(Database& database)
{
    for (const std::pair<CADacomb::GUID, bool>& entry : previousVisibilities)
    {
        std::shared_ptr<Asset> target = database.getProject().getAsset(entry.first);
        if (target)
        {
            target->setVisible(entry.second);
        }
    }
}

void SetAssetVisibilityCommand::redo(Database& database)
{
    for (const std::pair<CADacomb::GUID, bool>& entry : previousVisibilities)
    {
        std::shared_ptr<Asset> target = database.getProject().getAsset(entry.first);
        if (target)
        {
            target->setVisible(visible);
        }
    }
}

size_t SetAssetVisibilityCommand::getUndoSize() const
{
    return sizeof(SetAssetVisibilityCommand) + previousVisibilities.size() * sizeof(std::pair<CADacomb::GUID, bool>);
}

std::vector<CADacomb::GUID> SetAssetVisibilityCommand::collectSubtree(const CADacomb::SceneGraph::SceneGraph& graph, const CADacomb::GUID& rootId)
{
    std::vector<CADacomb::GUID>     result;
    std::unordered_set<std::string> visited;
    result.push_back(rootId);
    visited.insert(rootId.toString());

    for (size_t i = 0; i < result.size(); i++)
    {
        for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph.getConnections(result[i]))
        {
            std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
            if (conn && conn->getParentNodeId() == result[i])
            {
                const CADacomb::GUID& childId = conn->getChildNodeId();
                if (visited.insert(childId.toString()).second)
                {
                    result.push_back(childId);
                }
            }
        }
    }

    return result;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Polyglot/Node.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("SetAssetVisibilityCommand/SetsVisibilityAndSupportsUndoRedo")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);
    CHECK(asset->getVisible() == true);

    SetAssetVisibilityCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", asset->getId().toString() },
      {   "visible",                     false },
      { "recursive",                     false }
    }));

    size_t         initialRev = asset->getRevision();
    nlohmann::json res        = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "SetAssetVisibility");
    CHECK(res.at("assetGuid").get<std::string>() == asset->getId().toString());
    CHECK(res.at("visible").get<bool>() == false);
    CHECK(asset->getVisible() == false);
    CHECK(asset->getRevision() > initialRev);

    cmd.undo(database);
    CHECK(asset->getVisible() == true);

    cmd.redo(database);
    CHECK(asset->getVisible() == false);
}

TEST_CASE("SetAssetVisibilityCommand/RecursiveUpdatesSubtree")
{
    Database database;
    auto     parentAsset = std::make_shared<TriangulationAsset>();
    auto     childAsset  = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(parentAsset);
    database.getProject().addAsset(childAsset);

    std::shared_ptr<CADacomb::SceneGraph::SceneGraph> graph = database.getProject().getSceneGraph().lock();

    auto           parentBasePort   = std::make_unique<CADacomb::SceneGraph::BasePort>();
    CADacomb::GUID parentBasePortId = parentBasePort->getId();
    parentAsset->addPort(std::move(parentBasePort));

    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> childRootAttach = graph->getParentAttachment(childAsset->getId()).lock();
    REQUIRE(graph->disconnect(childRootAttach->getId()));

    CADacomb::SceneGraph::PortConnection attachConn;
    attachConn.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    attachConn.setParentNodeId(parentAsset->getId());
    attachConn.setParentPortId(parentBasePortId);
    attachConn.setChildNodeId(childAsset->getId());
    attachConn.setChildPortId(childAsset->getPorts()[0]->getId());
    REQUIRE(graph->connect(attachConn));

    SetAssetVisibilityCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", parentAsset->getId().toString() },
      {   "visible",                           false },
      { "recursive",                            true }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "SetAssetVisibility");
    CHECK_FALSE(parentAsset->getVisible());
    CHECK_FALSE(childAsset->getVisible());

    cmd.undo(database);
    CHECK(parentAsset->getVisible());
    CHECK(childAsset->getVisible());
}

TEST_CASE("SetAssetVisibilityCommand/AssetNotFound")
{
    Database                  database;
    SetAssetVisibilityCommand cmd;
    cmd.setInput(Polyglot::Node({
      { "assetGuid", CADacomb::GUID::random().toString() },
      {   "visible",                               false },
      { "recursive",                               false }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "Error");
    CHECK(res.at("command").get<std::string>() == "SetAssetVisibility");
    CHECK(res.at("errorType").get<std::string>() == "AssetNotFound");
}
#endif
