#include "Physics/Joint/Commands/CreateJointCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Database.h"
#include "Physics/Joint/JointAsset.h"

CreateJointCommand::CreateJointCommand() {}

CreateJointCommand::~CreateJointCommand() {}

std::string CreateJointCommand::getType() const
{
    return "CreateJoint";
}

int CreateJointCommand::getVersion() const
{
    return 1;
}

std::string CreateJointCommand::getDescription() const
{
    return "Command: CreateJoint\n"
           "Version: 1\n"
           "Purpose: Creates a new spatial JointAsset connected via Base ports.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateJoint\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"preset\": \"Fixed\" | \"Hinge\" | \"Slider\" | \"BallSocket\" | \"SwingTwistCone\" | \"Free\",\n"
           "  \"swingType\": \"Pyramid\" | \"Cone\",\n"
           "  \"parent\": <string> (optional parent asset GUID)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateJoint\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateJointCommand::isReadOnly() const
{
    return false;
}

void CreateJointCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
    preset    = CADacomb::Physics::jointPresetFromString(input["preset"].asString());
    swingType = CADacomb::Physics::jointSwingTypeFromString(input["swingType"].asString());
    parent    = CADacomb::GUID(input["parent"].asString());
}

Polyglot::Node CreateJointCommand::execute(Database& database)
{
    createdAsset = std::make_shared<JointAsset>(preset);
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setSwingType(swingType);
    database.getProject().addAsset(createdAsset);
    attachToParent(database);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateJointCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateJointCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateJointCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        attachToParent(database);
    }
}

size_t CreateJointCommand::getUndoSize() const
{
    return sizeof(CreateJointCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

void CreateJointCommand::attachToParent(Database& database) const
{
    if (parent.isEmpty() || !createdAsset)
    {
        return;
    }

    std::shared_ptr<CADacomb::SceneGraph::SceneGraph> graph       = database.getProject().getSceneGraph().lock();
    std::shared_ptr<const CADacomb::Scene::Asset>     parentAsset = graph->getAssets().getAsset(parent).lock();
    if (!parentAsset)
    {
        return;
    }

    CADacomb::GUID parentPortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : parentAsset->getPorts())
    {
        if (port->getType() == "Base" && port->getGender() == CADacomb::SceneGraph::PortGender::Female)
        {
            parentPortId = port->getId();
            break;
        }
    }

    CADacomb::GUID childPortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : createdAsset->getPorts())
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

    if (auto existing = graph->getParentAttachment(createdAsset->getId()).lock())
    {
        graph->disconnect(existing->getId());
    }

    CADacomb::SceneGraph::PortConnection conn;
    conn.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    conn.setParentNodeId(parent);
    conn.setParentPortId(parentPortId);
    conn.setChildNodeId(createdAsset->getId());
    conn.setChildPortId(childPortId);
    graph->connect(conn);
}
