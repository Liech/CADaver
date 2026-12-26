#include "Resources/Material/GetMaterialCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Material/MaterialResource.h"

#include <vector>

GetMaterialCommand::GetMaterialCommand() {}

GetMaterialCommand::~GetMaterialCommand() {}

std::string GetMaterialCommand::getType() const
{
    return "GetMaterial";
}

int GetMaterialCommand::getVersion() const
{
    return 1;
}

std::string GetMaterialCommand::getDescription() const
{
    return "Command: GetMaterial\n"
           "Version: 1\n"
           "Purpose: Queries the color and table index stored in a MaterialResource.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetMaterial\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetMaterial\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"color\": [<float>, <float>, <float>],\n"
           "  \"index\": <int>\n"
           "}";
}

bool GetMaterialCommand::isReadOnly() const
{
    return true;
}

void GetMaterialCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetMaterialCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto material = std::dynamic_pointer_cast<MaterialResource>(found);
    if (!material)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a MaterialResource: " + assetGuid.toString());
    }

    const glm::vec3& color = material->getColor();
    return createResponse({
      { "assetGuid",                                     assetGuid.toString() },
      {     "color", std::vector<Polyglot::Node>{ color.r, color.g, color.b } },
      {     "index",                   static_cast<int>(material->getIndex()) }
    });
}
