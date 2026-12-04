#include "Commands/SceneGraph/GetNodeConnectionsCommand.h"

GetNodeConnectionsCommand::GetNodeConnectionsCommand() {}

GetNodeConnectionsCommand::~GetNodeConnectionsCommand() {}

std::string GetNodeConnectionsCommand::getType() const
{
    return "GetNodeConnections";
}

int GetNodeConnectionsCommand::getVersion() const
{
    return 1;
}

std::string GetNodeConnectionsCommand::getDescription() const
{
    return "Command: GetNodeConnections\n"
           "Version: 1\n"
           "Purpose: Queries all PortConnections involving a specific SceneNode.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetNodeConnections\",\n"
           "  \"version\": 1,\n"
           "  \"node\": <string>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetNodeConnections\",\n"
           "  \"version\": 1,\n"
           "  \"node\": <string>,\n"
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

void GetNodeConnectionsCommand::setInput(const Polyglot::Node& input)
{
    node = CADacomb::GUID(input["node"].asString());
}

nlohmann::json GetNodeConnectionsCommand::execute(Database&)
{
    return createErrorResponse("NotImplemented", "GetNodeConnections is not implemented yet");
}
