#include "Resources/Gradient/Commands/GetColorGradientCommand.h"

#include "Core/Database/Database.h"
#include "Resources/Gradient/ColorGradientAsset.h"

GetColorGradientCommand::GetColorGradientCommand() {}

GetColorGradientCommand::~GetColorGradientCommand() {}

std::string GetColorGradientCommand::getType() const
{
    return "GetColorGradient";
}

int GetColorGradientCommand::getVersion() const
{
    return 1;
}

std::string GetColorGradientCommand::getDescription() const
{
    return "Command: GetColorGradient\n"
           "Version: 1\n"
           "Purpose: Queries the interpolation curve, color space, and stops stored in a ColorGradientAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetColorGradient\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetColorGradient\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"interpolation\": <int>,\n"
           "  \"colorSpace\": <int>,\n"
           "  \"stops\": [ {\"position\": <double>, \"color\": {\"r\": <float>, \"g\": <float>, \"b\": <float>, \"a\": <float>}}, ... ]\n"
           "}";
}

bool GetColorGradientCommand::isReadOnly() const
{
    return true;
}

void GetColorGradientCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetColorGradientCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto colorGradientAsset = std::dynamic_pointer_cast<ColorGradientAsset>(found);
    if (!colorGradientAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a ColorGradientAsset: " + assetGuid.toString());
    }

    const CADacomb::Interpolation::ColorGradient& grad      = colorGradientAsset->getColorGradient();
    nlohmann::json                                stopsJson = nlohmann::json::array();
    for (const CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>& stop : grad.getStops())
    {
        stopsJson.push_back({
          { "position",       stop.getPosition() },
          {    "color", stop.getValue().toJson() }
        });
    }

    return createResponse({
      {     "assetGuid",                      assetGuid.toString() },
      { "interpolation", static_cast<int>(grad.getInterpolation()) },
      {    "colorSpace",    static_cast<int>(grad.getColorSpace()) },
      {         "stops",                                 stopsJson }
    });
}
