#include "Commands/SceneGraph/CanConnectPortsCommand.h"

#include <stdexcept>

CanConnectPortsCommand::CanConnectPortsCommand() {}

CanConnectPortsCommand::~CanConnectPortsCommand() {}

std::string CanConnectPortsCommand::getType() const
{
    return "CanConnectPorts";
}

int CanConnectPortsCommand::getVersion() const
{
    return 1;
}

std::string CanConnectPortsCommand::getDescription() const
{
    return "Command: CanConnectPorts\n"
           "Version: 1\n"
           "Purpose: Checks whether a PortConnection between two ports is valid in the SceneGraph.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CanConnectPorts\",\n"
           "  \"version\": 1,\n"
           "  \"mode\": \"Attach\" | \"Link\",\n"
           "  \"parent\": <string>,\n"
           "  \"parentPort\": <string>,\n"
           "  \"child\": <string>,\n"
           "  \"childPort\": <string>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"CanConnectPorts\",\n"
           "  \"version\": 1,\n"
           "  \"canConnect\": <bool>\n"
           "}";
}

void CanConnectPortsCommand::setInput(const Polyglot::Node& input)
{
    std::string modeName = input["mode"].asString();
    if (modeName == "Attach")
    {
        mode = CADacomb::SceneGraph::ConnectionMode::Attach;
    }
    else if (modeName == "Link")
    {
        mode = CADacomb::SceneGraph::ConnectionMode::Link;
    }
    else
    {
        throw std::runtime_error("Unknown ConnectionMode: " + modeName);
    }

    parent     = CADacomb::GUID(input["parent"].asString());
    parentPort = CADacomb::GUID(input["parentPort"].asString());
    child      = CADacomb::GUID(input["child"].asString());
    childPort  = CADacomb::GUID(input["childPort"].asString());
}

nlohmann::json CanConnectPortsCommand::execute(Database&)
{
    return createErrorResponse("NotImplemented", "CanConnectPorts is not implemented yet");
}
