#include "Commands/Physics/Joint/CreateJointCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/MatrixPort.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Database/Asset/Joint/JointAsset.h"
#include "Database/Database.h"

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

void CreateJointCommand::setInput(const Polyglot::Node& input)
{
    name      = input["name"].asString();
    preset    = CADacomb::Physics::jointPresetFromString(input["preset"].asString());
    swingType = CADacomb::Physics::jointSwingTypeFromString(input["swingType"].asString());
    parent    = input.contains("parent") ? CADacomb::GUID(input["parent"].asString()) : CADacomb::GUID();
}

nlohmann::json CreateJointCommand::execute(Database& database)
{
    createdAsset = std::make_shared<JointAsset>(preset);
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

    if (auto existing = graph->getParentAttachment(createdAsset->getId()).lock())
    {
        registry.disconnect(existing->getId());
    }

    CADacomb::SceneGraph::PortConnection conn;
    conn.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    conn.setParentNodeId(parent);
    conn.setParentPortId(parentPortId);
    conn.setParentParameters(CADacomb::SceneGraph::MatrixPort::toParameters(glm::dmat4(1.0)));
    conn.setChildNodeId(createdAsset->getId());
    conn.setChildPortId(childPortId);
    registry.connect(conn);
}
