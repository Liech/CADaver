#include "Physics/Joint/Commands/CreateJointMotorCommand.h"

#include "Core/Database/Database.h"
#include "Physics/Joint/JointMotorResource.h"

CreateJointMotorCommand::CreateJointMotorCommand() {}

CreateJointMotorCommand::~CreateJointMotorCommand() {}

std::string CreateJointMotorCommand::getType() const
{
    return "CreateJointMotor";
}

int CreateJointMotorCommand::getVersion() const
{
    return 1;
}

std::string CreateJointMotorCommand::getDescription() const
{
    return "Command: CreateJointMotor\n"
           "Version: 1\n"
           "Purpose: Creates a JointMotorResource and optionally links it to a JointAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateJointMotor\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"axis\": \"LinearX\" | \"LinearY\" | \"LinearZ\" | \"AngularX\" | \"AngularY\" | \"AngularZ\",\n"
           "  \"mode\": \"Off\" | \"Velocity\" | \"Position\",\n"
           "  \"targetPosition\": <double>,\n"
           "  \"targetVelocity\": <double>,\n"
           "  \"stiffness\": <double>,\n"
           "  \"damping\": <double>,\n"
           "  \"maxForce\": <double>,\n"
           "  \"target\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateJointMotor\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateJointMotorCommand::isReadOnly() const
{
    return false;
}

void CreateJointMotorCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    name      = input["name"].asString();
    axis      = CADacomb::Physics::jointAxisFromString(input["axis"].asString());
    motor.setMode(CADacomb::Physics::jointMotorModeFromString(input["mode"].asString()));
    motor.setTargetPosition(input["targetPosition"].asDouble());
    motor.setTargetVelocity(input["targetVelocity"].asDouble());
    motor.setStiffness(input["stiffness"].asDouble());
    motor.setDamping(input["damping"].asDouble());
    motor.setMaxForce(input["maxForce"].asDouble());
    target = CADacomb::GUID(input["target"].asString());
}

Polyglot::Node CreateJointMotorCommand::execute(Database& database)
{
    createdAsset = std::make_shared<JointMotorResource>(axis);
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    createdAsset->setMotor(motor);
    database.getProject().addAsset(createdAsset);

    if (!target.isEmpty())
    {
        database.getProject().linkResource(target, createdAsset->getId(), "JointMotor");
    }

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateJointMotorCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateJointMotorCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateJointMotorCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        if (!target.isEmpty())
        {
            database.getProject().linkResource(target, createdAsset->getId(), "JointMotor");
        }
    }
}

size_t CreateJointMotorCommand::getUndoSize() const
{
    return sizeof(CreateJointMotorCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}
