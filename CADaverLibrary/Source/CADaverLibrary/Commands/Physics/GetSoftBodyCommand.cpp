#include "Commands/Physics/GetSoftBodyCommand.h"

#include "Database/Asset/Resource/SoftBodyResource.h"
#include "Database/Database.h"

GetSoftBodyCommand::GetSoftBodyCommand() {}

GetSoftBodyCommand::~GetSoftBodyCommand() {}

std::string GetSoftBodyCommand::getType() const
{
    return "GetSoftBody";
}

int GetSoftBodyCommand::getVersion() const
{
    return 1;
}

std::string GetSoftBodyCommand::getDescription() const
{
    return "Command: GetSoftBody\n"
           "Version: 1\n"
           "Purpose: Retrieves properties of a SoftBodyResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSoftBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSoftBody\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"mode\": <string>,\n"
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
           "}";
}

void GetSoftBodyCommand::setInput(const Polyglot::Node& input)
{
    asset = CADacomb::GUID(input["asset"].asString());
}

nlohmann::json GetSoftBodyCommand::execute(Database& database)
{
    std::shared_ptr<SoftBodyResource> body = std::dynamic_pointer_cast<SoftBodyResource>(database.getProject().getAsset(asset));
    if (!body)
    {
        return createErrorResponse("AssetNotFound", "SoftBodyResource not found: " + asset.toString());
    }

    return createResponse({
      {              "asset",                        body->getId().toString() },
      {               "name",                                 body->getName() },
      {               "mode", SoftBodyResource::modeToString(body->getMode()) },
      {               "mass",                                 body->getMass() },
      {           "pressure",                             body->getPressure() },
      {     "edgeCompliance",                       body->getEdgeCompliance() },
      {     "bendCompliance",                       body->getBendCompliance() },
      {   "volumeCompliance",                     body->getVolumeCompliance() },
      { "internalResolution",                   body->getInternalResolution() },
      {            "damping",                              body->getDamping() },
      {           "friction",                             body->getFriction() },
      {        "restitution",                          body->getRestitution() },
      {   "solverIterations",                     body->getSolverIterations() }
    });
}
