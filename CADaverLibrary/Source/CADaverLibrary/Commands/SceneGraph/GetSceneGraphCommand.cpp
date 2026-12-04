#include "Commands/SceneGraph/GetSceneGraphCommand.h"

GetSceneGraphCommand::GetSceneGraphCommand() {}

GetSceneGraphCommand::~GetSceneGraphCommand() {}

std::string GetSceneGraphCommand::getType() const
{
    return "GetSceneGraph";
}

int GetSceneGraphCommand::getVersion() const
{
    return 1;
}

std::string GetSceneGraphCommand::getDescription() const
{
    return "Command: GetSceneGraph\n"
           "Version: 1\n"
           "Purpose: Queries the complete SceneGraph including root, all nodes with their ports, and all connections.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSceneGraph\",\n"
           "  \"version\": 1\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSceneGraph\",\n"
           "  \"version\": 1,\n"
           "  \"root\": <string>,\n"
           "  \"nodes\": [\n"
           "    {\n"
           "      \"node\": <string>,\n"
           "      \"ports\": [\n"
           "        {\n"
           "          \"port\": <string>,\n"
           "          \"name\": <string>,\n"
           "          \"className\": <string>,\n"
           "          \"type\": <string>,\n"
           "          \"gender\": \"Male\" | \"Female\" | \"Neutral\",\n"
           "          \"dimensionCount\": <size_t>,\n"
           "          \"maxAttachments\": <size_t>,\n"
           "          \"maxLinks\": <size_t>,\n"
           "          \"defaultParameters\": [<double>, ...]\n"
           "        }\n"
           "      ]\n"
           "    }\n"
           "  ],\n"
           "  \"connections\": [\n"
           "    {\n"
           "      \"connection\": <string>,\n"
           "      \"mode\": \"Attach\" | \"Link\",\n"
           "      \"parent\": <string>,\n"
           "      \"parentPort\": <string>,\n"
           "      \"parentParameters\": [<double>, ...],\n"
           "      \"child\": <string>,\n"
           "      \"childPort\": <string>,\n"
           "      \"childParameters\": [<double>, ...]\n"
           "    }\n"
           "  ]\n"
           "}";
}

nlohmann::json GetSceneGraphCommand::execute(Database&)
{
    return createErrorResponse("NotImplemented", "GetSceneGraph is not implemented yet");
}
