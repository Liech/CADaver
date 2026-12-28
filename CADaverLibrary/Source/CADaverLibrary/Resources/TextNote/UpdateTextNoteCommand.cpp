#include "Resources/TextNote/UpdateTextNoteCommand.h"

#include "Core/Database/Database.h"
#include "Resources/TextNote/TextNoteAsset.h"

UpdateTextNoteCommand::UpdateTextNoteCommand() {}

UpdateTextNoteCommand::~UpdateTextNoteCommand() {}

std::string UpdateTextNoteCommand::getType() const
{
    return "UpdateTextNote";
}

int UpdateTextNoteCommand::getVersion() const
{
    return 1;
}

std::string UpdateTextNoteCommand::getDescription() const
{
    return "Command: UpdateTextNote\n"
           "Version: 1\n"
           "Purpose: Updates the text content of an existing TextNoteAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateTextNote\",\n"
           "  \"version\": 1,\n"
           "  \"asset\": <string>,\n"
           "  \"text\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateTextNote\",\n"
           "  \"version\": 1\n"
           "}";
}

bool UpdateTextNoteCommand::isReadOnly() const
{
    return false;
}

std::vector<AssetAccessRequest> UpdateTextNoteCommand::getRequiredAssets(const Database&) const
{
    return { AssetAccessRequest(asset, AssetAccessMode::ExclusiveWrite) };
}

void UpdateTextNoteCommand::setInput(const Polyglot::Node& input)
{
    asset = CADacomb::GUID(input["asset"].asString());
    text  = input["text"].asString();
}

Polyglot::Node UpdateTextNoteCommand::execute(Database& database)
{
    std::shared_ptr<TextNoteAsset> target = std::dynamic_pointer_cast<TextNoteAsset>(database.getProject().getAsset(asset));
    if (!target)
    {
        return createErrorResponse("AssetNotFound", "TextNoteAsset not found: " + asset.toString());
    }

    previousText = target->getText();
    target->setText(text);
    return createResponse();
}

bool UpdateTextNoteCommand::isUndoable() const
{
    return true;
}

void UpdateTextNoteCommand::undo(Database& database)
{
    std::shared_ptr<TextNoteAsset> target = std::dynamic_pointer_cast<TextNoteAsset>(database.getProject().getAsset(asset));
    if (target)
    {
        target->setText(previousText);
    }
}

void UpdateTextNoteCommand::redo(Database& database)
{
    std::shared_ptr<TextNoteAsset> target = std::dynamic_pointer_cast<TextNoteAsset>(database.getProject().getAsset(asset));
    if (target)
    {
        target->setText(text);
    }
}

size_t UpdateTextNoteCommand::getUndoSize() const
{
    return sizeof(UpdateTextNoteCommand) + text.size() + previousText.size();
}
