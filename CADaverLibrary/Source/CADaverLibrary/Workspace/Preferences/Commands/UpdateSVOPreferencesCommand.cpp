#include "Workspace/Preferences/Commands/UpdateSVOPreferencesCommand.h"

#include "Core/Database/Database.h"

UpdateSVOPreferencesCommand::UpdateSVOPreferencesCommand() {}

UpdateSVOPreferencesCommand::~UpdateSVOPreferencesCommand() {}

std::string UpdateSVOPreferencesCommand::getType() const
{
    return "UpdateSVOPreferences";
}

int UpdateSVOPreferencesCommand::getVersion() const
{
    return 1;
}

std::string UpdateSVOPreferencesCommand::getDescription() const
{
    return "Command: UpdateSVOPreferences\n"
           "Version: 1\n"
           "Purpose: Updates GPU SVO raycasting settings (render mode, pixel LOD scale, max tree depth).\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateSVOPreferences\",\n"
           "  \"version\": 1,\n"
           "  \"preferences\": {\n"
           "    \"renderMode\": <int>,\n"
           "    \"minPixelSize\": <double>,\n"
           "    \"maxDepth\": <int>,\n"
           "    \"rebuildRequested\": <bool>,\n"
           "    \"rebuildCounter\": <int>\n"
           "  }\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateSVOPreferences\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateSVOPreferencesCommand::isReadOnly() const
{
    return false;
}

void UpdateSVOPreferencesCommand::setInput(const Polyglot::Node& node)
{
    preferencesData = node["preferences"];
}

Polyglot::Node UpdateSVOPreferencesCommand::execute(Database& database)
{
    auto& svoPreferences = database.getPreferences().getSVOPreferences();
    previousPreferences  = svoPreferences;
    svoPreferences.fromNode(preferencesData);
    newPreferences = svoPreferences;

    return createResponse();
}

bool UpdateSVOPreferencesCommand::isUndoable() const
{
    return true;
}

void UpdateSVOPreferencesCommand::undo(Database& database)
{
    database.getPreferences().getSVOPreferences() = previousPreferences;
}

void UpdateSVOPreferencesCommand::redo(Database& database)
{
    database.getPreferences().getSVOPreferences() = newPreferences;
}

size_t UpdateSVOPreferencesCommand::getUndoSize() const
{
    return sizeof(UpdateSVOPreferencesCommand);
}
