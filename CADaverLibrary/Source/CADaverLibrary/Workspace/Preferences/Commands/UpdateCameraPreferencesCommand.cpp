#include "Workspace/Preferences/Commands/UpdateCameraPreferencesCommand.h"

#include "Core/Database/Database.h"

UpdateCameraPreferencesCommand::UpdateCameraPreferencesCommand() {}

UpdateCameraPreferencesCommand::~UpdateCameraPreferencesCommand() {}

std::string UpdateCameraPreferencesCommand::getType() const
{
    return "UpdateCameraPreferences";
}

int UpdateCameraPreferencesCommand::getVersion() const
{
    return 1;
}

std::string UpdateCameraPreferencesCommand::getDescription() const
{
    return "Command: UpdateCameraPreferences\n"
           "Version: 1\n"
           "Purpose: Updates camera settings (FOV, clip planes, resolution, sensitivity, camera mode).\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateCameraPreferences\",\n"
           "  \"version\": 1,\n"
           "  \"preferences\": {\n"
           "    \"cameraMode\": <int>,\n"
           "    \"cameraSpeed\": <float>,\n"
           "    \"rotationSensitivity\": <double>,\n"
           "    \"fov\": <float>,\n"
           "    \"nearPlane\": <float>,\n"
           "    \"farPlane\": <float>,\n"
           "    \"resolution\": [<float>, <float>]\n"
           "  }\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateCameraPreferences\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateCameraPreferencesCommand::isReadOnly() const
{
    return false;
}

void UpdateCameraPreferencesCommand::setInput(const Polyglot::Node& node)
{
    preferencesData = node["preferences"];
}

Polyglot::Node UpdateCameraPreferencesCommand::execute(Database& database)
{
    auto& cameraPreferences = database.getPreferences().getCameraPreferences();
    previousPreferences     = cameraPreferences;
    cameraPreferences.fromNode(preferencesData);
    newPreferences = cameraPreferences;

    return createResponse();
}

bool UpdateCameraPreferencesCommand::isUndoable() const
{
    return true;
}

void UpdateCameraPreferencesCommand::undo(Database& database)
{
    database.getPreferences().getCameraPreferences() = previousPreferences;
}

void UpdateCameraPreferencesCommand::redo(Database& database)
{
    database.getPreferences().getCameraPreferences() = newPreferences;
}

size_t UpdateCameraPreferencesCommand::getUndoSize() const
{
    return sizeof(UpdateCameraPreferencesCommand);
}
