#include "Geometry/Curve/Commands/GetCurveAssetCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Curve/CurveAsset.h"

GetCurveAssetCommand::GetCurveAssetCommand() {}

GetCurveAssetCommand::~GetCurveAssetCommand() {}

std::string GetCurveAssetCommand::getType() const
{
    return "GetCurveAsset";
}

int GetCurveAssetCommand::getVersion() const
{
    return 1;
}

std::string GetCurveAssetCommand::getDescription() const
{
    return "Command: GetCurveAsset\n"
           "Version: 1\n"
           "Purpose: Returns control points and curve metadata for a CurveAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetCurveAsset\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool GetCurveAssetCommand::isReadOnly() const
{
    return true;
}

void GetCurveAssetCommand::setInput(const Polyglot::Node& node)
{
    assetGuid = CADacomb::GUID(node["assetGuid"].asString());
}

Polyglot::Node GetCurveAssetCommand::execute(Database& database)
{
    if (!database.getProject().hasAsset(assetGuid))
    {
        return createErrorResponse("AssetNotFound", "Asset not found: " + assetGuid.toString());
    }

    auto curveAsset = std::dynamic_pointer_cast<CurveAsset>(database.getProject().getAsset(assetGuid));
    if (!curveAsset)
    {
        return createErrorResponse("InvalidAssetType", "Asset is not a CurveAsset: " + assetGuid.toString());
    }

    nlohmann::json ptsJson = nlohmann::json::array();
    for (const glm::dvec3& pt : curveAsset->getControlPoints())
    {
        ptsJson.push_back({ pt.x, pt.y, pt.z });
    }

    return createResponse({
      {     "assetGuid",                                 assetGuid.toString() },
      {     "curveKind", CurveAsset::KindToString(curveAsset->getCurveKind()) },
      { "controlPoints",                                              ptsJson },
      {        "closed",                               curveAsset->isClosed() },
      {   "interpolate",                        curveAsset->isInterpolating() }
    });
}
