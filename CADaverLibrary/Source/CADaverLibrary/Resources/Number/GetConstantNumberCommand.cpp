#include "Resources/Number/GetConstantNumberCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Number/ConstantNumberAsset.h"

GetConstantNumberCommand::GetConstantNumberCommand() {}

GetConstantNumberCommand::~GetConstantNumberCommand() {}

std::string GetConstantNumberCommand::getType() const
{
    return "GetConstantNumber";
}

int GetConstantNumberCommand::getVersion() const
{
    return 1;
}

std::string GetConstantNumberCommand::getDescription() const
{
    return "Command: GetConstantNumber\n"
           "Version: 1\n"
           "Purpose: Returns the scalar value of a ConstantNumberAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetConstantNumber\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetConstantNumber\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"value\": <double>\n"
           "}";
}

bool GetConstantNumberCommand::isReadOnly() const
{
    return true;
}

void GetConstantNumberCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetConstantNumberCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto numberAsset = std::dynamic_pointer_cast<ConstantNumberAsset>(found);
    if (!numberAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a ConstantNumberAsset: " + assetGuid.toString());
    }

    return createResponse({
      { "assetGuid",    assetGuid.toString() },
      {     "value", numberAsset->getValue() }
    });
}
