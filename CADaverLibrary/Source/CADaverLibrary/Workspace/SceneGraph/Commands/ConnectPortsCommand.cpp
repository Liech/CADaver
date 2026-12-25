#include "Workspace/SceneGraph/Commands/ConnectPortsCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/FixedPort.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Database.h"
#include "Core/Database/Project.h"
#include "Core/Utility/MatrixJson.h"

ConnectPortsCommand::ConnectPortsCommand() {}

ConnectPortsCommand::~ConnectPortsCommand() {}

std::string ConnectPortsCommand::getType() const
{
    return "ConnectPorts";
}

int ConnectPortsCommand::getVersion() const
{
    return 1;
}

std::string ConnectPortsCommand::getDescription() const
{
    return "Command: ConnectPorts\n"
           "Version: 1\n"
           "Purpose: Creates a PortConnection between a parent port and a child port in the SceneGraph.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConnectPorts\",\n"
           "  \"version\": 1,\n"
           "  \"mode\": \"Attach\" | \"Link\",\n"
           "  \"parent\": <string>,\n"
           "  \"parentPort\": <string>,\n"
           "  \"parentParameters\": [<double>, ...],\n"
           "  \"child\": <string>,\n"
           "  \"childPort\": <string>,\n"
           "  \"childParameters\": [<double>, ...]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConnectPorts\",\n"
           "  \"version\": 1,\n"
           "  \"connection\": <string>\n"
           "}";
}

void ConnectPortsCommand::setInput(const Polyglot::Node& input)
{
    mode                   = CADacomb::SceneGraph::connectionModeFromString(input["mode"].asString());
    parent                 = CADacomb::GUID(input["parent"].asString());
    parentPort             = CADacomb::GUID(input["parentPort"].asString());
    parentParameters       = input["parentParameters"].toJson().get<std::vector<double>>();
    child                  = CADacomb::GUID(input["child"].asString());
    childPort              = CADacomb::GUID(input["childPort"].asString());
    childParameters        = input["childParameters"].toJson().get<std::vector<double>>();
    localOffset            = MatrixJson::fromJson(input["localOffset"].toJson());
    preserveWorldTransform = input["preserveWorldTransform"].asBool();
}

Polyglot::Node ConnectPortsCommand::execute(Database& database)
{
    std::vector<double> effectiveParentParameters = parentParameters;
    glm::dmat4          effectiveLocalOffset      = localOffset;

    if (mode == CADacomb::SceneGraph::ConnectionMode::Attach && preserveWorldTransform)
    {
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph      = database.getProject().getSceneGraph().lock();
        std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  parentNode = graph->getNode(parent).lock();
        std::shared_ptr<const CADacomb::SceneGraph::Port>       port       = parentNode ? parentNode->getPort(parentPort).lock() : nullptr;
        if (port)
        {
            glm::dmat4 parentWorld    = graph->getWorldTransform(parent);
            glm::dmat4 childWorld     = graph->getWorldTransform(child);
            glm::dmat4 targetLocal    = glm::inverse(parentWorld) * childWorld;
            effectiveParentParameters = port->matrixToPort(targetLocal);
            if (std::dynamic_pointer_cast<const CADacomb::SceneGraph::FixedPort>(port))
            {
                effectiveLocalOffset = glm::dmat4(1.0);
            }
            else
            {
                glm::dmat4 portMatrix = port->portToMatrix(effectiveParentParameters);
                effectiveLocalOffset  = glm::inverse(parentWorld * portMatrix) * childWorld;
            }
        }
    }

    CADacomb::SceneGraph::PortConnection portConnection;
    portConnection.setMode(mode);
    portConnection.setParentNodeId(parent);
    portConnection.setParentPortId(parentPort);
    portConnection.setParentParameters(effectiveParentParameters);
    portConnection.setChildNodeId(child);
    portConnection.setChildPortId(childPort);
    portConnection.setChildParameters(childParameters);
    portConnection.setLocalOffset(effectiveLocalOffset);

    hasPreviousAttachment = false;
    if (mode == CADacomb::SceneGraph::ConnectionMode::Attach)
    {
        std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>     graph    = database.getProject().getSceneGraph().lock();
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> existing = graph->getParentAttachment(child).lock();
        if (existing)
        {
            previousAttachment    = *existing;
            hasPreviousAttachment = true;
            database.getProject().getAssetRegistry().disconnect(previousAttachment.getId());
        }
    }

    if (!database.getProject().getAssetRegistry().connect(portConnection))
    {
        if (hasPreviousAttachment)
        {
            database.getProject().getAssetRegistry().connect(previousAttachment);
            hasPreviousAttachment = false;
        }
        return createErrorResponse("CannotConnect", "Unable to connect the specified ports");
    }

    createdConnection = portConnection;

    if (mode == CADacomb::SceneGraph::ConnectionMode::Link)
    {
        std::shared_ptr<Asset> childAsset = database.getProject().getAsset(child);
        if (childAsset)
        {
            childAsset->markModified();
        }
    }

    return createResponse({
      { "connection", createdConnection.getId().toString() }
    });
}

bool ConnectPortsCommand::isUndoable() const
{
    return true;
}

void ConnectPortsCommand::undo(Database& database)
{
    database.getProject().getAssetRegistry().disconnect(createdConnection.getId());
    if (hasPreviousAttachment)
    {
        database.getProject().getAssetRegistry().connect(previousAttachment);
    }

    if (mode == CADacomb::SceneGraph::ConnectionMode::Link)
    {
        std::shared_ptr<Asset> childAsset = database.getProject().getAsset(child);
        if (childAsset)
        {
            childAsset->markModified();
        }
    }
}

void ConnectPortsCommand::redo(Database& database)
{
    if (hasPreviousAttachment)
    {
        database.getProject().getAssetRegistry().disconnect(previousAttachment.getId());
    }
    database.getProject().getAssetRegistry().connect(createdConnection);

    if (mode == CADacomb::SceneGraph::ConnectionMode::Link)
    {
        std::shared_ptr<Asset> childAsset = database.getProject().getAsset(child);
        if (childAsset)
        {
            childAsset->markModified();
        }
    }
}

size_t ConnectPortsCommand::getUndoSize() const
{
    size_t size = sizeof(ConnectPortsCommand) + (parentParameters.size() + childParameters.size()) * sizeof(double);
    if (hasPreviousAttachment)
    {
        size += (previousAttachment.getParentParameters().size() + previousAttachment.getChildParameters().size()) * sizeof(double);
    }
    return size;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("ConnectPortsCommand/ConnectUndoAndRedo")
{
    Database database;
    auto     asset = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(asset);

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>     graph      = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>      root       = graph->getRootNode().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>      node       = asset->getSceneNode().lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> attachment = graph->getParentAttachment(asset->getId()).lock();

    REQUIRE(database.getProject().getAssetRegistry().disconnect(attachment->getId()));
    CHECK(graph->getParentAttachment(asset->getId()).expired());

    glm::dmat4 translation = glm::translate(glm::dmat4(1.0), glm::dvec3(4.0, 5.0, 6.0));

    ConnectPortsCommand cmd;
    cmd.setInput(Polyglot::Node({
      {                   "mode",                                "Attach" },
      {                 "parent",                root->getId().toString() },
      {             "parentPort", root->getPorts()[0]->getId().toString() },
      {       "parentParameters",                 nlohmann::json::array() },
      {                  "child",               asset->getId().toString() },
      {              "childPort", node->getPorts()[0]->getId().toString() },
      {        "childParameters",                 nlohmann::json::array() },
      {            "localOffset",         MatrixJson::toJson(translation) },
      { "preserveWorldTransform",                                   false }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    CHECK(res.at("type").get<std::string>() == "ConnectPorts");
    CADacomb::GUID createdId(res.at("connection").get<std::string>());
    CHECK_FALSE(createdId.isEmpty());
    CHECK(asset->getWorldTransform() == translation);

    cmd.undo(database);
    CHECK(graph->getConnection(createdId).expired());
    CHECK(graph->getParentAttachment(asset->getId()).expired());

    cmd.redo(database);
    CHECK_FALSE(graph->getConnection(createdId).expired());
    CHECK(asset->getWorldTransform() == translation);
}

TEST_CASE("ConnectPortsCommand/ReattachReplacesPreviousAndUndoesCleanly")
{
    Database database;
    auto     parentAsset = std::make_shared<TriangulationAsset>();
    auto     childAsset  = std::make_shared<TriangulationAsset>();
    database.getProject().addAsset(parentAsset);
    database.getProject().addAsset(childAsset);

    glm::dmat4 parentTransform = glm::translate(glm::dmat4(1.0), glm::dvec3(10.0, 0.0, 0.0));
    glm::dmat4 childInitial    = glm::translate(glm::dmat4(1.0), glm::dvec3(1.0, 2.0, 3.0));
    REQUIRE(database.getProject().setAssetTransformation(parentAsset->getId(), parentTransform));
    REQUIRE(database.getProject().setAssetTransformation(childAsset->getId(), childInitial));

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph      = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  parentNode = parentAsset->getSceneNode().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  childNode  = childAsset->getSceneNode().lock();

    glm::dmat4 localOffset = glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 5.0, 0.0));

    ConnectPortsCommand cmd;
    cmd.setInput(Polyglot::Node({
      {                   "mode",                                      "Attach" },
      {                 "parent",               parentAsset->getId().toString() },
      {             "parentPort", parentNode->getPorts()[1]->getId().toString() },
      {       "parentParameters",                       nlohmann::json::array() },
      {                  "child",                childAsset->getId().toString() },
      {              "childPort",  childNode->getPorts()[0]->getId().toString() },
      {        "childParameters",                       nlohmann::json::array() },
      {            "localOffset",               MatrixJson::toJson(localOffset) },
      { "preserveWorldTransform",                                         false }
    }));

    nlohmann::json res = cmd.execute(database).toJson();
    REQUIRE(res.at("type").get<std::string>() == "ConnectPorts");
    CHECK(childAsset->getWorldTransform() == parentTransform * localOffset);

    cmd.undo(database);
    CHECK(childAsset->getWorldTransform() == childInitial);
    CHECK(graph->getParentAttachment(childAsset->getId()).lock()->getParentNodeId() == graph->getRootNode().lock()->getId());

    cmd.redo(database);
    CHECK(childAsset->getWorldTransform() == parentTransform * localOffset);
    CHECK(graph->getParentAttachment(childAsset->getId()).lock()->getParentNodeId() == parentAsset->getId());

    ConnectPortsCommand invalidCycle;
    invalidCycle.setInput(Polyglot::Node({
      {                   "mode",                                      "Attach" },
      {                 "parent",                childAsset->getId().toString() },
      {             "parentPort",  childNode->getPorts()[1]->getId().toString() },
      {       "parentParameters",                       nlohmann::json::array() },
      {                  "child",               parentAsset->getId().toString() },
      {              "childPort", parentNode->getPorts()[0]->getId().toString() },
      {        "childParameters",                       nlohmann::json::array() },
      {            "localOffset",           MatrixJson::toJson(glm::dmat4(1.0)) },
      { "preserveWorldTransform",                                         false }
    }));
    nlohmann::json err = invalidCycle.execute(database).toJson();
    CHECK(err.at("type").get<std::string>() == "Error");
    CHECK(parentAsset->getWorldTransform() == parentTransform);
    CHECK_FALSE(graph->getParentAttachment(parentAsset->getId()).expired());
}
#endif
