#include "Commands/ColorTable/UpdateColorTableCommand.h"

#include "Database/Asset/Resource/ColorTableResource.h"
#include "Database/Database.h"

UpdateColorTableCommand::UpdateColorTableCommand() {}

UpdateColorTableCommand::~UpdateColorTableCommand() {}

std::string UpdateColorTableCommand::getType() const
{
    return "UpdateColorTable";
}

int UpdateColorTableCommand::getVersion() const
{
    return 1;
}

std::string UpdateColorTableCommand::getDescription() const
{
    return "Command: UpdateColorTable\n"
           "Version: 1\n"
           "Purpose: Updates the color entries of a ColorTableResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateColorTable\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"colors\": [ {\"r\": <float>, \"g\": <float>, \"b\": <float>, \"a\": <float>}, ... ]\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateColorTable\",\n"
           "  \"version\": 1\n"
           "}";
}

void UpdateColorTableCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
    newColors.clear();
    if (input.contains("colors") && input["colors"].isArray())
    {
        for (const Polyglot::Node& entry : input["colors"].asArray())
        {
            if (entry.isString())
            {
                newColors.push_back(CADacomb::Interpolation::Color::fromHex(entry.asString()));
            }
            else
            {
                newColors.push_back(CADacomb::Interpolation::Color::fromJson(entry.toJson()));
            }
        }
    }
}

Polyglot::Node UpdateColorTableCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto colorTable = std::dynamic_pointer_cast<ColorTableResource>(found);
    if (!colorTable)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a ColorTableResource: " + assetGuid.toString());
    }

    previousColors = colorTable->getColorTable().getColors();
    colorTable->setColorTable(CADacomb::Interpolation::ColorTable(newColors));
    executed = true;

    return createResponse();
}

bool UpdateColorTableCommand::isUndoable() const
{
    return executed;
}

void UpdateColorTableCommand::undo(Database& database)
{
    auto colorTable = std::dynamic_pointer_cast<ColorTableResource>(database.getProject().getAsset(assetGuid));
    if (colorTable)
    {
        colorTable->setColorTable(CADacomb::Interpolation::ColorTable(previousColors));
    }
}

void UpdateColorTableCommand::redo(Database& database)
{
    auto colorTable = std::dynamic_pointer_cast<ColorTableResource>(database.getProject().getAsset(assetGuid));
    if (colorTable)
    {
        colorTable->setColorTable(CADacomb::Interpolation::ColorTable(newColors));
    }
}

size_t UpdateColorTableCommand::getUndoSize() const
{
    return sizeof(UpdateColorTableCommand) + (previousColors.capacity() + newColors.capacity()) * sizeof(CADacomb::Interpolation::Color);
}
