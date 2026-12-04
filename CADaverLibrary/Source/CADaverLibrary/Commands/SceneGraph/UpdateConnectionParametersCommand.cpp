#include "Commands/SceneGraph/UpdateConnectionParametersCommand.h"

UpdateConnectionParametersCommand::UpdateConnectionParametersCommand() {}

UpdateConnectionParametersCommand::~UpdateConnectionParametersCommand() {}

std::string UpdateConnectionParametersCommand::getType() const
{
    return "UpdateConnectionParameters";
}

int UpdateConnectionParametersCommand::getVersion() const
{
    return 1;
}

std::string UpdateConnectionParametersCommand::getDescription() const
{
    return "Command: UpdateConnectionParameters\n"
           "Version: 1\n"
           "Purpose: Updates parent and child parameters of an existing PortConnection.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateConnectionParameters\",\n"
           "  \"version\": 1,\n"
           "  \"connection\": <string>,\n"
           "  \"parentParameters\": [<double>, ...],\n"
           "  \"childParameters\": [<double>, ...]\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateConnectionParameters\",\n"
           "  \"version\": 1\n"
           "}";
}

void UpdateConnectionParametersCommand::setInput(const Polyglot::Node& node)
{
    connection       = CADacomb::GUID(node["connection"].asString());
    parentParameters = node["parentParameters"].toJson().get<std::vector<double>>();
    childParameters  = node["childParameters"].toJson().get<std::vector<double>>();
}

nlohmann::json UpdateConnectionParametersCommand::execute(Database&)
{
    return createErrorResponse("NotImplemented", "UpdateConnectionParameters is not implemented yet");
}

bool UpdateConnectionParametersCommand::isUndoable() const
{
    return true;
}

void UpdateConnectionParametersCommand::undo(Database&) {}

void UpdateConnectionParametersCommand::redo(Database&) {}

size_t UpdateConnectionParametersCommand::getUndoSize() const
{
    return sizeof(UpdateConnectionParametersCommand);
}

bool UpdateConnectionParametersCommand::isMergeable() const
{
    return true;
}

bool UpdateConnectionParametersCommand::merge(const Command&)
{
    return false;
}
