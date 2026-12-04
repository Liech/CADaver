#include "Commands/SceneGraph/GetNodePortsCommand.h"

GetNodePortsCommand::GetNodePortsCommand() {}

GetNodePortsCommand::~GetNodePortsCommand() {}

std::string GetNodePortsCommand::getType() const
{
    return "GetNodePorts";
}

int GetNodePortsCommand::getVersion() const
{
    return 1;
}

std::string GetNodePortsCommand::getDescription() const
{
    return "Command: GetNodePorts\n"
           "Version: 1\n"
           "Purpose: Queries all ports of a specific SceneNode.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetNodePorts\",\n"
           "  \"version\": 1,\n"
           "  \"node\": <string>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetNodePorts\",\n"
           "  \"version\": 1,\n"
           "  \"node\": <string>,\n"
           "  \"ports\": [\n"
           "    {\n"
           "      \"port\": <string>,\n"
           "      \"name\": <string>,\n"
           "      \"className\": <string>,\n"
           "      \"type\": <string>,\n"
           "      \"gender\": \"Male\" | \"Female\" | \"Neutral\",\n"
           "      \"dimensionCount\": <size_t>,\n"
           "      \"maxAttachments\": <size_t>,\n"
           "      \"maxLinks\": <size_t>,\n"
           "      \"defaultParameters\": [<double>, ...]\n"
           "    }\n"
           "  ]\n"
           "}";
}

void GetNodePortsCommand::setInput(const Polyglot::Node& input)
{
    node = CADacomb::GUID(input["node"].asString());
}

nlohmann::json GetNodePortsCommand::execute(Database&)
{
    return createErrorResponse("NotImplemented", "GetNodePorts is not implemented yet");
}
