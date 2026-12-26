#include "Workspace/Preferences/Commands/UpdateRenderPreferencesCommand.h"

#include "Core/Database/Database.h"

UpdateRenderPreferencesCommand::UpdateRenderPreferencesCommand() {}

UpdateRenderPreferencesCommand::~UpdateRenderPreferencesCommand() {}

std::string UpdateRenderPreferencesCommand::getType() const
{
    return "UpdateRenderPreferences";
}

int UpdateRenderPreferencesCommand::getVersion() const
{
    return 1;
}

std::string UpdateRenderPreferencesCommand::getDescription() const
{
    return "Command: UpdateRenderPreferences\n"
           "Version: 1\n"
           "Purpose: Updates rendering settings (mesh color, wireframe mode, wireframe color, cull mode).\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateRenderPreferences\",\n"
           "  \"version\": 1,\n"
           "  \"preferences\": {\n"
           "    \"meshColor\": [<float>, <float>, <float>],\n"
           "    \"wireframeMode\": <int>,\n"
           "    \"wireframeColor\": [<float>, <float>, <float>],\n"
           "    \"cullMode\": <int>\n"
           "  }\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateRenderPreferences\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateRenderPreferencesCommand::isReadOnly() const
{
    return false;
}

void UpdateRenderPreferencesCommand::setInput(const Polyglot::Node& node)
{
    preferencesData = node["preferences"];
}

Polyglot::Node UpdateRenderPreferencesCommand::execute(Database& database)
{
    auto& renderPreferences = database.getPreferences().getRenderPreferences();
    previousPreferences     = renderPreferences;
    renderPreferences.fromNode(preferencesData);
    newPreferences = renderPreferences;

    return createResponse();
}

bool UpdateRenderPreferencesCommand::isUndoable() const
{
    return true;
}

void UpdateRenderPreferencesCommand::undo(Database& database)
{
    database.getPreferences().getRenderPreferences() = previousPreferences;
}

void UpdateRenderPreferencesCommand::redo(Database& database)
{
    database.getPreferences().getRenderPreferences() = newPreferences;
}

size_t UpdateRenderPreferencesCommand::getUndoSize() const
{
    return sizeof(UpdateRenderPreferencesCommand);
}
