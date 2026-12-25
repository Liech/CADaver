#include "Physics/RigidBody/CreateRigidBodyCommand.h"

#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "Physics/RigidBody/RigidBodyResource.h"
#include "Core/Database/Database.h"

CreateRigidBodyCommand::CreateRigidBodyCommand() {}

CreateRigidBodyCommand::~CreateRigidBodyCommand() {}

std::string CreateRigidBodyCommand::getType() const
{
    return "CreateRigidBody";
}

int CreateRigidBodyCommand::getVersion() const
{
    return 1;
}

std::string CreateRigidBodyCommand::getDescription() const
{
    return "Command: CreateRigidBody\n"
           "Version: 1\n"
           "Purpose: Creates a new RigidBodyResource and optionally links it 1:1 to a target asset's Physics port.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"name\": <string>,\n"
           "  \"isStatic\": <bool>,\n"
           "  \"target\": <string> (empty string for unlinked, or target asset GUID)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateRigidBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

void CreateRigidBodyCommand::setInput(const Polyglot::Node& input)
{
    name     = input["name"].asString();
    isStatic = input["isStatic"].asBool();
    target   = CADacomb::GUID(input["target"].asString());
}

Polyglot::Node CreateRigidBodyCommand::execute(Database& database)
{
    createdAsset = std::make_shared<RigidBodyResource>(isStatic);
    createdAsset->setName(name);
    database.getProject().addAsset(createdAsset);
    linkToTarget(database);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateRigidBodyCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateRigidBodyCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateRigidBodyCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        linkToTarget(database);
    }
}

size_t CreateRigidBodyCommand::getUndoSize() const
{
    return sizeof(CreateRigidBodyCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

void CreateRigidBodyCommand::linkToTarget(Database& database) const
{
    if (target.isEmpty() || !createdAsset)
    {
        return;
    }

    CADacomb::Scene::AssetRegistry&                         registry   = database.getProject().getAssetRegistry();
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph      = registry.getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  targetNode = graph->getNode(target).lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  sourceNode = graph->getNode(createdAsset->getId()).lock();
    if (!targetNode || !sourceNode)
    {
        return;
    }

    CADacomb::GUID targetPortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : targetNode->getPorts())
    {
        if (port->getType() == "Physics" && port->getGender() == CADacomb::SceneGraph::PortGender::Female)
        {
            targetPortId = port->getId();
            break;
        }
    }

    CADacomb::GUID sourcePortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : sourceNode->getPorts())
    {
        if (port->getType() == "Physics" && port->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            sourcePortId = port->getId();
            break;
        }
    }

    if (targetPortId.isEmpty() || sourcePortId.isEmpty())
    {
        return;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(target, targetPortId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> existing = weakConn.lock();
        if (existing && existing->getMode() == CADacomb::SceneGraph::ConnectionMode::Link)
        {
            registry.disconnect(existing->getId());
        }
    }

    CADacomb::SceneGraph::PortConnection link;
    link.setMode(CADacomb::SceneGraph::ConnectionMode::Link);
    link.setParentNodeId(target);
    link.setParentPortId(targetPortId);
    link.setChildNodeId(createdAsset->getId());
    link.setChildPortId(sourcePortId);
    registry.connect(link);
}
