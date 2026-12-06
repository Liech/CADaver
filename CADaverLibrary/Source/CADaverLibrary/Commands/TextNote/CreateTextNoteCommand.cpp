#include "Commands/TextNote/CreateTextNoteCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/MatrixPort.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Database/Asset/TextNoteAsset.h"
#include "Database/Database.h"

#include <glm/glm.hpp>

CreateTextNoteCommand::CreateTextNoteCommand() {}

CreateTextNoteCommand::~CreateTextNoteCommand() {}

std::string CreateTextNoteCommand::getType() const
{
    return "CreateTextNote";
}

int CreateTextNoteCommand::getVersion() const
{
    return 1;
}

std::string CreateTextNoteCommand::getDescription() const
{
    return "Command: CreateTextNote\n"
           "Version: 1\n"
           "Purpose: Creates a new TextNoteAsset in the project and optionally attaches it under a parent node.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateTextNote\",\n"
           "  \"version\": 1,\n"
           "  \"name\": <string>,\n"
           "  \"text\": <string>,\n"
           "  \"parent\": <string> (empty string for Root, or parent asset GUID)\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateTextNote\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

void CreateTextNoteCommand::setInput(const Polyglot::Node& input)
{
    name   = input["name"].asString();
    text   = input["text"].asString();
    parent = CADacomb::GUID(input["parent"].asString());
}

nlohmann::json CreateTextNoteCommand::execute(Database& database)
{
    createdAsset = std::make_shared<TextNoteAsset>(text);
    createdAsset->setName(name);
    database.getProject().addAsset(createdAsset);
    attachToParent(database);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateTextNoteCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateTextNoteCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateTextNoteCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        attachToParent(database);
    }
}

size_t CreateTextNoteCommand::getUndoSize() const
{
    return sizeof(CreateTextNoteCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

void CreateTextNoteCommand::attachToParent(Database& database) const
{
    if (parent.isEmpty() || !createdAsset)
    {
        return;
    }

    CADacomb::Scene::AssetRegistry&                         registry   = database.getProject().getAssetRegistry();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph      = registry.getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  parentNode = graph->getNode(parent).lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  childNode  = graph->getNode(createdAsset->getId()).lock();
    if (!parentNode || !childNode)
    {
        return;
    }

    CADacomb::GUID parentPortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : parentNode->getPorts())
    {
        if (port->getType() == "Base" && port->getGender() == CADacomb::SceneGraph::PortGender::Female)
        {
            parentPortId = port->getId();
            break;
        }
    }

    CADacomb::GUID childPortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : childNode->getPorts())
    {
        if (port->getType() == "Base" && port->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            childPortId = port->getId();
            break;
        }
    }

    if (parentPortId.isEmpty() || childPortId.isEmpty())
    {
        return;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(createdAsset->getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> existing = weakConn.lock();
        if (existing && existing->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach && existing->getChildNodeId() == createdAsset->getId())
        {
            registry.disconnect(existing->getId());
        }
    }

    CADacomb::SceneGraph::PortConnection connection;
    connection.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    connection.setParentNodeId(parent);
    connection.setParentPortId(parentPortId);
    connection.setParentParameters(CADacomb::SceneGraph::MatrixPort::toParameters(glm::dmat4(1.0)));
    connection.setChildNodeId(createdAsset->getId());
    connection.setChildPortId(childPortId);
    registry.connect(connection);
}

#ifdef ISTESTPROJECT
#include "Database/Asset/Geometry/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("CreateTextNoteCommand/CreatesAttachedToParentAndSupportsUndoRedo")
{
    Database database;
    auto     triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setName("Part");
    database.getProject().addAsset(triAsset);

    CreateTextNoteCommand cmd;
    cmd.setInput(Polyglot::Node({
      {   "name",                      "Note1" },
      {   "text",                 "Check edge" },
      { "parent", triAsset->getId().toString() }
    }));

    nlohmann::json res = cmd.execute(database);
    REQUIRE(res.at("type").get<std::string>() == "CreateTextNote");
    CADacomb::GUID noteId(res.at("asset").get<std::string>());
    REQUIRE(database.getProject().hasAsset(noteId));

    auto graph            = database.getProject().getSceneGraph().lock();
    bool attachedToParent = false;
    for (const auto& weakConn : graph->getConnections(noteId))
    {
        auto conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach && conn->getParentNodeId() == triAsset->getId())
        {
            attachedToParent = true;
        }
    }
    CHECK(attachedToParent);

    cmd.undo(database);
    CHECK_FALSE(database.getProject().hasAsset(noteId));

    cmd.redo(database);
    CHECK(database.getProject().hasAsset(noteId));
}
#endif
