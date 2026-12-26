#include "Region/GetBoxRegionCommand.h"

#include "Core/Database/Database.h"
#include "Region/BoxRegionAsset.h"

#include <vector>

GetBoxRegionCommand::GetBoxRegionCommand() {}

GetBoxRegionCommand::~GetBoxRegionCommand() {}

std::string GetBoxRegionCommand::getType() const
{
    return "GetBoxRegion";
}

int GetBoxRegionCommand::getVersion() const
{
    return 1;
}

std::string GetBoxRegionCommand::getDescription() const
{
    return "Command: GetBoxRegion\n"
           "Version: 1\n"
           "Purpose: Queries the local min and max bounds of a BoxRegionAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetBoxRegion\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetBoxRegion\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"min\": [<double>, <double>, <double>],\n"
           "  \"max\": [<double>, <double>, <double>]\n"
           "}";
}

bool GetBoxRegionCommand::isReadOnly() const
{
    return true;
}

void GetBoxRegionCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetBoxRegionCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto box = std::dynamic_pointer_cast<BoxRegionAsset>(found);
    if (!box)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a BoxRegionAsset: " + assetGuid.toString());
    }

    const glm::dvec3& minPt = box->getBounds().getMin();
    const glm::dvec3& maxPt = box->getBounds().getMax();
    return createResponse({
      { "assetGuid",                                     assetGuid.toString() },
      {       "min", std::vector<Polyglot::Node>{ minPt.x, minPt.y, minPt.z } },
      {       "max", std::vector<Polyglot::Node>{ maxPt.x, maxPt.y, maxPt.z } }
    });
}
