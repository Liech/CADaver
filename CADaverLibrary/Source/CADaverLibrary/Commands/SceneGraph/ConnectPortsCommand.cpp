#include "Commands/SceneGraph/ConnectPortsCommand.h"

#include <stdexcept>

ConnectPortsCommand::ConnectPortsCommand() {}

ConnectPortsCommand::~ConnectPortsCommand() {}

std::string ConnectPortsCommand::getType() const
{
    return "ConnectPorts";
}

int ConnectPortsCommand::getVersion() const
{
    return 1;
}

std::string ConnectPortsCommand::getDescription() const
{
    return "Command: ConnectPorts\n"
           "Version: 1\n"
           "Purpose: Creates a PortConnection between a parent port and a child port in the SceneGraph.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConnectPorts\",\n"
           "  \"version\": 1,\n"
           "  \"mode\": \"Attach\" | \"Link\",\n"
           "  \"parent\": <string>,\n"
           "  \"parentPort\": <string>,\n"
           "  \"parentParameters\": [<double>, ...],\n"
           "  \"child\": <string>,\n"
           "  \"childPort\": <string>,\n"
           "  \"childParameters\": [<double>, ...]\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ConnectPorts\",\n"
           "  \"version\": 1,\n"
           "  \"connection\": <string>\n"
           "}";
}

void ConnectPortsCommand::setInput(const Polyglot::Node& node)
{
    std::string modeName = node["mode"].asString();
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

    parent           = CADacomb::GUID(node["parent"].asString());
    parentPort       = CADacomb::GUID(node["parentPort"].asString());
    parentParameters = node["parentParameters"].toJson().get<std::vector<double>>();
    child            = CADacomb::GUID(node["child"].asString());
    childPort        = CADacomb::GUID(node["childPort"].asString());
    childParameters  = node["childParameters"].toJson().get<std::vector<double>>();
}

nlohmann::json ConnectPortsCommand::execute(Database&)
{
    return createErrorResponse("NotImplemented", "ConnectPorts is not implemented yet");
}

bool ConnectPortsCommand::isUndoable() const
{
    return true;
}

void ConnectPortsCommand::undo(Database&) {}

void ConnectPortsCommand::redo(Database&) {}

size_t ConnectPortsCommand::getUndoSize() const
{
    return sizeof(ConnectPortsCommand);
}
