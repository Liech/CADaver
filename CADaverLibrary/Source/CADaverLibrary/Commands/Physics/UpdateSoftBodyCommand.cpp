#include "Commands/Physics/UpdateSoftBodyCommand.h"

#include "Database/Asset/Resource/SoftBodyResource.h"
#include "Database/Database.h"

UpdateSoftBodyCommand::UpdateSoftBodyCommand() {}

UpdateSoftBodyCommand::~UpdateSoftBodyCommand() {}

std::string UpdateSoftBodyCommand::getType() const
{
    return "UpdateSoftBody";
}

int UpdateSoftBodyCommand::getVersion() const
{
    return 1;
}

std::string UpdateSoftBodyCommand::getDescription() const
{
    return "Command: UpdateSoftBody\n"
           "Version: 1\n"
           "Purpose: Updates properties of an existing SoftBodyResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateSoftBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>,\n"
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
           "  \"solverIterations\": <int>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateSoftBody\",\n"
           "  \"version\": 1\n"
           "}";
}

void UpdateSoftBodyCommand::setInput(const Polyglot::Node& input)
{
    asset                 = CADacomb::GUID(input["asset"].asString());
    newMode               = SoftBodyResource::modeFromString(input["mode"].asString());
    newMass               = input["mass"].asDouble();
    newPressure           = input["pressure"].asDouble();
    newEdgeCompliance     = input["edgeCompliance"].asDouble();
    newBendCompliance     = input["bendCompliance"].asDouble();
    newVolumeCompliance   = input["volumeCompliance"].asDouble();
    newInternalResolution = static_cast<int>(input["internalResolution"].asDouble());
    newDamping            = input["damping"].asDouble();
    newFriction           = input["friction"].asDouble();
    newRestitution        = input["restitution"].asDouble();
    newSolverIterations   = static_cast<int>(input["solverIterations"].asDouble());
}

nlohmann::json UpdateSoftBodyCommand::execute(Database& database)
{
    std::shared_ptr<SoftBodyResource> body = std::dynamic_pointer_cast<SoftBodyResource>(database.getProject().getAsset(asset));
    if (!body)
    {
        return createErrorResponse("AssetNotFound", "SoftBodyResource not found: " + asset.toString());
    }

    previousMode               = body->getMode();
    previousMass               = body->getMass();
    previousPressure           = body->getPressure();
    previousEdgeCompliance     = body->getEdgeCompliance();
    previousBendCompliance     = body->getBendCompliance();
    previousVolumeCompliance   = body->getVolumeCompliance();
    previousInternalResolution = body->getInternalResolution();
    previousDamping            = body->getDamping();
    previousFriction           = body->getFriction();
    previousRestitution        = body->getRestitution();
    previousSolverIterations   = body->getSolverIterations();

    body->setMode(newMode);
    body->setMass(newMass);
    body->setPressure(newPressure);
    body->setEdgeCompliance(newEdgeCompliance);
    body->setBendCompliance(newBendCompliance);
    body->setVolumeCompliance(newVolumeCompliance);
    body->setInternalResolution(newInternalResolution);
    body->setDamping(newDamping);
    body->setFriction(newFriction);
    body->setRestitution(newRestitution);
    body->setSolverIterations(newSolverIterations);
    executed = true;

    return createResponse();
}

bool UpdateSoftBodyCommand::isUndoable() const
{
    return executed;
}

void UpdateSoftBodyCommand::undo(Database& database)
{
    std::shared_ptr<SoftBodyResource> body = std::dynamic_pointer_cast<SoftBodyResource>(database.getProject().getAsset(asset));
    if (body)
    {
        body->setMode(previousMode);
        body->setMass(previousMass);
        body->setPressure(previousPressure);
        body->setEdgeCompliance(previousEdgeCompliance);
        body->setBendCompliance(previousBendCompliance);
        body->setVolumeCompliance(previousVolumeCompliance);
        body->setInternalResolution(previousInternalResolution);
        body->setDamping(previousDamping);
        body->setFriction(previousFriction);
        body->setRestitution(previousRestitution);
        body->setSolverIterations(previousSolverIterations);
    }
}

void UpdateSoftBodyCommand::redo(Database& database)
{
    std::shared_ptr<SoftBodyResource> body = std::dynamic_pointer_cast<SoftBodyResource>(database.getProject().getAsset(asset));
    if (body)
    {
        body->setMode(newMode);
        body->setMass(newMass);
        body->setPressure(newPressure);
        body->setEdgeCompliance(newEdgeCompliance);
        body->setBendCompliance(newBendCompliance);
        body->setVolumeCompliance(newVolumeCompliance);
        body->setInternalResolution(newInternalResolution);
        body->setDamping(newDamping);
        body->setFriction(newFriction);
        body->setRestitution(newRestitution);
        body->setSolverIterations(newSolverIterations);
    }
}

size_t UpdateSoftBodyCommand::getUndoSize() const
{
    return sizeof(UpdateSoftBodyCommand);
}
