#include "Workspace/Preferences/Commands/UpdateUIPreferencesCommand.h"

#include "Core/Database/Database.h"

UpdateUIPreferencesCommand::UpdateUIPreferencesCommand() {}

UpdateUIPreferencesCommand::~UpdateUIPreferencesCommand() {}

std::string UpdateUIPreferencesCommand::getType() const
{
    return "UpdateUIPreferences";
}

int UpdateUIPreferencesCommand::getVersion() const
{
    return 1;
}

std::string UpdateUIPreferencesCommand::getDescription() const
{
    return "Command: UpdateUIPreferences\n"
           "Version: 1\n"
           "Purpose: Updates user interface settings (UI scale, theme index, background color, system console visibility).\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateUIPreferences\",\n"
           "  \"version\": 1,\n"
           "  \"preferences\": {\n"
           "    \"uiScale\": <float>,\n"
           "    \"themeIndex\": <int>,\n"
           "    \"backgroundColor\": [<float>, <float>, <float>, <float>],\n"
           "    \"systemConsoleEnabled\": <bool>\n"
           "  }\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateUIPreferences\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateUIPreferencesCommand::isReadOnly() const
{
    return false;
}

void UpdateUIPreferencesCommand::setInput(const Polyglot::Node& node)
{
    preferencesData = node["preferences"];
}

Polyglot::Node UpdateUIPreferencesCommand::execute(Database& database)
{
    auto& uiPreferences = database.getPreferences().getUIPreferences();
    previousPreferences = uiPreferences;
    uiPreferences.fromNode(preferencesData);
    newPreferences = uiPreferences;

    return createResponse();
}

bool UpdateUIPreferencesCommand::isUndoable() const
{
    return true;
}

void UpdateUIPreferencesCommand::undo(Database& database)
{
    database.getPreferences().getUIPreferences() = previousPreferences;
}

void UpdateUIPreferencesCommand::redo(Database& database)
{
    database.getPreferences().getUIPreferences() = newPreferences;
}

size_t UpdateUIPreferencesCommand::getUndoSize() const
{
    return sizeof(UpdateUIPreferencesCommand);
}
