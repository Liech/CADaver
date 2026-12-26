#include "Resources/ColorTable/GetColorTableCommand.h"

#include "Core/Database/Database.h"
#include "Resources/ColorTable/ColorTableResource.h"

GetColorTableCommand::GetColorTableCommand() {}

GetColorTableCommand::~GetColorTableCommand() {}

std::string GetColorTableCommand::getType() const
{
    return "GetColorTable";
}

int GetColorTableCommand::getVersion() const
{
    return 1;
}

std::string GetColorTableCommand::getDescription() const
{
    return "Command: GetColorTable\n"
           "Version: 1\n"
           "Purpose: Queries the colors stored in a ColorTableResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetColorTable\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetColorTable\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"colors\": [ {\"r\": <float>, \"g\": <float>, \"b\": <float>, \"a\": <float>}, ... ]\n"
           "}";
}

bool GetColorTableCommand::isReadOnly() const
{
    return true;
}

void GetColorTableCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetColorTableCommand::execute(Database& database)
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

    nlohmann::json colorsJson = nlohmann::json::array();
    for (const CADacomb::Interpolation::Color& color : colorTable->getColorTable().getColors())
    {
        colorsJson.push_back(color.toJson());
    }

    return createResponse({
      { "assetGuid", assetGuid.toString() },
      {    "colors",           colorsJson }
    });
}
