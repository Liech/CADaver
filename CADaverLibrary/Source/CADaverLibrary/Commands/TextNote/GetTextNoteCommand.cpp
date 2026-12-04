#include "Commands/TextNote/GetTextNoteCommand.h"

#include "Database/Asset/TextNoteAsset.h"
#include "Database/Database.h"

GetTextNoteCommand::GetTextNoteCommand() {}

GetTextNoteCommand::~GetTextNoteCommand() {}

std::string GetTextNoteCommand::getType() const
{
    return "GetTextNote";
}

int GetTextNoteCommand::getVersion() const
{
    return 1;
}

std::string GetTextNoteCommand::getDescription() const
{
    return "Command: GetTextNote\n"
           "Version: 1\n"
           "Purpose: Queries name and text content of a TextNoteAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetTextNote\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>\n"
           "}\n\n"
           "Input Stream: None\n"
           "Output Stream: None\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetTextNote\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>,\n"
           "  \"name\": <string>,\n"
           "  \"text\": <string>\n"
           "}";
}

void GetTextNoteCommand::setInput(const Polyglot::Node& input)
{
    asset = CADacomb::GUID(input["asset"].asString());
}

nlohmann::json GetTextNoteCommand::execute(Database& database)
{
    std::shared_ptr<const TextNoteAsset> target = std::dynamic_pointer_cast<const TextNoteAsset>(database.getProject().getAsset(asset));
    if (!target)
    {
        return createErrorResponse("AssetNotFound", "TextNoteAsset not found: " + asset.toString());
    }

    return createResponse({
      { "asset",  asset.toString() },
      {  "name", target->getName() },
      {  "text", target->getText() }
    });
}
