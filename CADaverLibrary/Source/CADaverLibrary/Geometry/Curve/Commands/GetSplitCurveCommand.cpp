#include "Geometry/Curve/Commands/GetSplitCurveCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Curve/SplitCurveAsset.h"

GetSplitCurveCommand::GetSplitCurveCommand() {}

GetSplitCurveCommand::~GetSplitCurveCommand() {}

std::string GetSplitCurveCommand::getType() const
{
    return "GetSplitCurve";
}

int GetSplitCurveCommand::getVersion() const
{
    return 1;
}

std::string GetSplitCurveCommand::getDescription() const
{
    return "Command: GetSplitCurve\n"
           "Version: 1\n"
           "Purpose: Queries the mode, parameters, linked input curve, and evaluated sub-curve count of a SplitCurveAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSplitCurve\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetSplitCurve\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"mode\": <int>,\n"
           "  \"modeName\": <string>,\n"
           "  \"count\": <size_t>,\n"
           "  \"distance\": <double>,\n"
           "  \"linkedCurveGuid\": <string>,\n"
           "  \"outputCurveCount\": <size_t>\n"
           "}";
}

bool GetSplitCurveCommand::isReadOnly() const
{
    return true;
}

void GetSplitCurveCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetSplitCurveCommand::execute(Database& database)
{
    std::shared_ptr<Asset> found = database.getProject().getAsset(assetGuid);
    if (!found)
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto splitAsset = std::dynamic_pointer_cast<SplitCurveAsset>(found);
    if (!splitAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a SplitCurveAsset: " + assetGuid.toString());
    }

    const Project&                            project     = database.getProject();
    std::shared_ptr<const Asset>              linkedCurve = splitAsset->findLinkedCurveSource(project);
    std::vector<CADacomb::CAD::SplineSampler> evaluated   = splitAsset->evaluateCurves(project);

    return createResponse({
      {        "assetGuid",                                            assetGuid.toString() },
      {             "mode",                    static_cast<int>(splitAsset->getSplitMode()) },
      {         "modeName",       SplitCurveAsset::modeToString(splitAsset->getSplitMode()) },
      {            "count",                                          splitAsset->getCount() },
      {         "distance",                                       splitAsset->getDistance() },
      {  "linkedCurveGuid", linkedCurve ? linkedCurve->getId().toString() : std::string("") },
      { "outputCurveCount",                                                evaluated.size() }
    });
}
