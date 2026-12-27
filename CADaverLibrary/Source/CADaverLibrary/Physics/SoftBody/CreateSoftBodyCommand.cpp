#include "Physics/SoftBody/CreateSoftBodyCommand.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Database.h"
#include "Physics/SoftBody/SoftBodyResource.h"

CreateSoftBodyCommand::CreateSoftBodyCommand() {}

CreateSoftBodyCommand::~CreateSoftBodyCommand() {}

std::string CreateSoftBodyCommand::getType() const
{
    return "CreateSoftBody";
}

int CreateSoftBodyCommand::getVersion() const
{
    return 1;
}

std::string CreateSoftBodyCommand::getDescription() const
{
    return "Command: CreateSoftBody\n"
           "Version: 1\n"
           "Purpose: Creates a new SoftBodyResource and optionally links it 1:1 to a target asset's SoftBody port.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateSoftBody\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"mode\": \"Balloon\" | \"InternalStruts\" | \"Volumetric\",\n"
           "  \"mass\": <number>,\n"
           "  \"pressure\": <number>,\n"
           "  \"edgeCompliance\": <number>,\n"
           "  \"bendCompliance\": <number>,\n"
           "  \"volumeCompliance\": <number>,\n"
           "  \"internalResolution\": <int>,\n"
           "  \"damping\": <number>,\n"
           "  \"friction\": <number>,\n"
           "  \"restitution\": <number>,\n"
           "  \"solverIterations\": <int>,\n"
           "  \"target\": <string> (empty string for unlinked, or target asset GUID)\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CreateSoftBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}";
}

bool CreateSoftBodyCommand::isReadOnly() const
{
    return false;
}

void CreateSoftBodyCommand::setInput(const Polyglot::Node& input)
{
    assetGuid          = CADacomb::GUID(input["assetGuid"].asString());
    name               = input["name"].asString();
    mode               = SoftBodyResource::modeFromString(input["mode"].asString());
    mass               = input["mass"].asDouble();
    pressure           = input["pressure"].asDouble();
    edgeCompliance     = input["edgeCompliance"].asDouble();
    bendCompliance     = input["bendCompliance"].asDouble();
    volumeCompliance   = input["volumeCompliance"].asDouble();
    internalResolution = static_cast<int>(input["internalResolution"].asDouble());
    damping            = input["damping"].asDouble();
    friction           = input["friction"].asDouble();
    restitution        = input["restitution"].asDouble();
    solverIterations   = static_cast<int>(input["solverIterations"].asDouble());
    target             = CADacomb::GUID(input["target"].asString());
}

Polyglot::Node CreateSoftBodyCommand::execute(Database& database)
{
    createdAsset = std::make_shared<SoftBodyResource>(mode, mass, pressure, edgeCompliance, bendCompliance, volumeCompliance, internalResolution, damping, friction, restitution, solverIterations);
    createdAsset->setId(assetGuid);
    createdAsset->setName(name);
    database.getProject().addAsset(createdAsset);
    linkToTarget(database);

    return createResponse({
      { "asset", createdAsset->getId().toString() }
    });
}

bool CreateSoftBodyCommand::isUndoable() const
{
    return createdAsset != nullptr;
}

void CreateSoftBodyCommand::undo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().removeAsset(createdAsset->getId());
    }
}

void CreateSoftBodyCommand::redo(Database& database)
{
    if (createdAsset)
    {
        database.getProject().addAsset(createdAsset);
        linkToTarget(database);
    }
}

size_t CreateSoftBodyCommand::getUndoSize() const
{
    return sizeof(CreateSoftBodyCommand) + (createdAsset ? createdAsset->getSizeInBytes() : 0);
}

void CreateSoftBodyCommand::linkToTarget(Database& database) const
{
    if (target.isEmpty() || !createdAsset)
    {
        return;
    }

    database.getProject().linkResource(target, createdAsset->getId(), "SoftBody");
}
