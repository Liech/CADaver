#include "Physics/Joint/Commands/CreateJointLimitCommand.h"

#include "Core/Database/Database.h"
#include "Physics/Joint/JointLimitResource.h"

CreateJointLimitCommand::CreateJointLimitCommand() {}

CreateJointLimitCommand::~CreateJointLimitCommand() {}

std::string CreateJointLimitCommand::getType() const
{
    return "CreateJointLimit";
}

int CreateJointLimitCommand::getVersion() const
{
    return 1;
}

std::string CreateJointLimitCommand::getDescription() const
{
    return "Command: CreateJointLimit\n"
           "Version: 1\n"
           "Purpose: Creates a JointLimitResource and optionally links it to a JointAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateJointLimit\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"axis\": \"LinearX\" | \"LinearY\" | \"LinearZ\" | \"AngularX\" | \"AngularY\" | \"AngularZ\",\n"
           "  \"hardMode\": \"Free\" | \"Locked\" | \"Limited\",\n"
           "  \"hardMin\": <double>,\n"
           "  \"hardMax\": <double>,\n"
           "  \"softEnabled\": <bool>,\n"
           "  \"softMin\": <double>,\n"
           "  \"softMax\": <double>,\n"
           "  \"softStiffness\": <double>,\n"
           "  \"softDamping\": <double>,\n"
           "  \"friction\": <double>,\n"
           "  \"target\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateJointLimit\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateJointLimitCommand::isReadOnly() const
{
    return false;
}

void CreateJointLimitCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
    axis      = CADacomb::Physics::jointAxisFromString(input["axis"].asString());
    hardLimit = CADacomb::Physics::HardLimit(CADacomb::Physics::jointDofModeFromString(input["hardMode"].asString()), input["hardMin"].asDouble(), input["hardMax"].asDouble());
    softLimit.setEnabled(input["softEnabled"].asBool());
    softLimit.setMin(input["softMin"].asDouble());
    softLimit.setMax(input["softMax"].asDouble());
    softLimit.setStiffness(input["softStiffness"].asDouble());
    softLimit.setDamping(input["softDamping"].asDouble());
    friction = input["friction"].asDouble();
    target   = CADacomb::GUID(input["target"].asString());
}

Polyglot::Node CreateJointLimitCommand::execute(Database& database)
{
    createdAsset = std::make_shared<JointLimitResource>(axis);
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setHardLimit(hardLimit);
    createdAsset->setSoftLimit(softLimit);
    createdAsset->setFriction(friction);
    database.getProject().addAsset(createdAsset);

    if (!target.isEmpty())
    {
        database.getProject().linkResource(target, createdAsset->getId(), "JointLimit");
    }

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateJointLimitCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateJointLimitCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateJointLimitCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        if (!target.isEmpty())
        {
            database.getProject().linkResource(target, createdAsset->getId(), "JointLimit");
        }
    }
}

size_t CreateJointLimitCommand::getUndoSize() const
{
    return sizeof(CreateJointLimitCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
