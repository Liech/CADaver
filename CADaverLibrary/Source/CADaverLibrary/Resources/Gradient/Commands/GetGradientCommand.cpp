#include "Resources/Gradient/Commands/GetGradientCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Gradient/GradientAsset.h"

GetGradientCommand::GetGradientCommand() {}

GetGradientCommand::~GetGradientCommand() {}

std::string GetGradientCommand::getType() const
{
    return "GetGradient";
}

int GetGradientCommand::getVersion() const
{
    return 1;
}

std::string GetGradientCommand::getDescription() const
{
    return "Command: GetGradient\n"
           "Version: 1\n"
           "Purpose: Queries the interpolation curve and stops stored in a GradientAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetGradient\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetGradient\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"interpolation\": <int>,\n"
           "  \"stops\": [ {\"position\": <double>, \"value\": <double>}, ... ]\n"
           "}";
}

bool GetGradientCommand::isReadOnly() const
{
    return true;
}

void GetGradientCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetGradientCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto gradientAsset = std::dynamic_pointer_cast<GradientAsset>(found);
    if (!gradientAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a GradientAsset: " + assetGuid.toString());
    }

    const CADacomb::Interpolation::Gradient& grad      = gradientAsset->getGradient();
    nlohmann::json                           stopsJson = nlohmann::json::array();
    for (const CADacomb::Interpolation::GradientStop<double>& stop : grad.getStops())
    {
        stopsJson.push_back({
          { "position", stop.getPosition() },
          {    "value",    stop.getValue() }
        });
    }

    return createResponse({
      {     "assetGuid",                      assetGuid.toString() },
      { "interpolation", static_cast<int>(grad.getInterpolation()) },
      {         "stops",                                 stopsJson }
    });
}
