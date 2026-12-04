#include "Commands/SceneGraph/GetTransformCommand.h"

GetTransformCommand::GetTransformCommand() {}

GetTransformCommand::~GetTransformCommand() {}

std::string GetTransformCommand::getType() const
{
    return "GetTransform";
}

int GetTransformCommand::getVersion() const
{
    return 1;
}

std::string GetTransformCommand::getDescription() const
{
    return "Command: GetTransform\n"
           "Version: 1\n"
           "Purpose: Returns the 4x4 world transformation matrix of a SceneNode.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetTransform\",\n"
           "  \"version\": 1,\n"
           "  \"node\": <string>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetTransform\",\n"
           "  \"version\": 1,\n"
           "  \"transform\": [<double> x16, column-major]\n"
           "}";
}

void GetTransformCommand::setInput(const Polyglot::Node& input)
{
    node = CADacomb::GUID(input["node"].asString());
}

nlohmann::json GetTransformCommand::execute(Database&)
{
    return createErrorResponse("NotImplemented", "GetTransform is not implemented yet");
}
