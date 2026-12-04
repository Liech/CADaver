#include "Commands/SceneGraph/DisconnectPortsCommand.h"

DisconnectPortsCommand::DisconnectPortsCommand() {}

DisconnectPortsCommand::~DisconnectPortsCommand() {}

std::string DisconnectPortsCommand::getType() const
{
    return "DisconnectPorts";
}

int DisconnectPortsCommand::getVersion() const
{
    return 1;
}

std::string DisconnectPortsCommand::getDescription() const
{
    return "Command: DisconnectPorts\n"
           "Version: 1\n"
           "Purpose: Disconnects an existing PortConnection in the SceneGraph.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"DisconnectPorts\",\n"
           "  \"version\": 1,\n"
           "  \"connection\": <string>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"DisconnectPorts\",\n"
           "  \"version\": 1\n"
           "}";
}

void DisconnectPortsCommand::setInput(const Polyglot::Node& node)
{
    connection = CADacomb::GUID(node["connection"].asString());
}

nlohmann::json DisconnectPortsCommand::execute(Database&)
{
    return createErrorResponse("NotImplemented", "DisconnectPorts is not implemented yet");
}

bool DisconnectPortsCommand::isUndoable() const
{
    return true;
}

void DisconnectPortsCommand::undo(Database&) {}

void DisconnectPortsCommand::redo(Database&) {}

size_t DisconnectPortsCommand::getUndoSize() const
{
    return sizeof(DisconnectPortsCommand);
}
