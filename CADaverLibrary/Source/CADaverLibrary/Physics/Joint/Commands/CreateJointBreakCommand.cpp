#include "Physics/Joint/Commands/CreateJointBreakCommand.h"

#include "Core/Database/Database.h"
#include "Physics/Joint/JointBreakResource.h"

CreateJointBreakCommand::CreateJointBreakCommand() {}

CreateJointBreakCommand::~CreateJointBreakCommand() {}

std::string CreateJointBreakCommand::getType() const
{
    return "CreateJointBreak";
}

int CreateJointBreakCommand::getVersion() const
{
    return 1;
}

std::string CreateJointBreakCommand::getDescription() const
{
    return "Command: CreateJointBreak\n"
           "Version: 1\n"
           "Purpose: Creates a JointBreakResource and optionally links it to a JointAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateJointBreak\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"enabled\": <bool>,\n"
           "  \"maxForce\": <double>,\n"
           "  \"maxTorque\": <double>,\n"
           "  \"target\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateJointBreak\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateJointBreakCommand::isReadOnly() const
{
    return false;
}

void CreateJointBreakCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
    breakConfig.setEnabled(input["enabled"].asBool());
    breakConfig.setMaxForce(input["maxForce"].asDouble());
    breakConfig.setMaxTorque(input["maxTorque"].asDouble());
    target = CADacomb::GUID(input["target"].asString());
}

Polyglot::Node CreateJointBreakCommand::execute(Database& database)
{
    createdAsset = std::make_shared<JointBreakResource>(breakConfig);
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    database.getProject().addAsset(createdAsset);

    if (!target.isEmpty())
    {
        database.getProject().linkResource(target, createdAsset->getId(), "JointBreak");
    }

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateJointBreakCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateJointBreakCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateJointBreakCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        if (!target.isEmpty())
        {
            database.getProject().linkResource(target, createdAsset->getId(), "JointBreak");
        }
    }
}

size_t CreateJointBreakCommand::getUndoSize() const
{
    return sizeof(CreateJointBreakCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
