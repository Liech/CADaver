#include "Geometry/Sdf/Commands/GetCurveSdfCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Sdf/CurveSdfAsset.h"

GetCurveSdfCommand::GetCurveSdfCommand() {}

GetCurveSdfCommand::~GetCurveSdfCommand() {}

std::string GetCurveSdfCommand::getType() const
{
    return "GetCurveSdf";
}

int GetCurveSdfCommand::getVersion() const
{
    return 1;
}

std::string GetCurveSdfCommand::getDescription() const
{
    return "Command: GetCurveSdf\n"
           "Version: 1\n"
           "Purpose: Returns formula and parameters of a CurveSdfAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetCurveSdf\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"GetCurveSdf\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"expression\": <string>,\n"
           "  \"helper\": <string>,\n"
           "  \"samplesPerCurve\": <size_t>,\n"
           "  \"smoothBlend\": <double>,\n"
           "  \"padding\": <double>,\n"
           "  \"linkedCurveCount\": <size_t>\n"
           "}";
}

bool GetCurveSdfCommand::isReadOnly() const
{
    return true;
}

void GetCurveSdfCommand::setInput(const Polyglot::Node& input)
{
    assetGuid = CADacomb::GUID(input["assetGuid"].asString());
}

Polyglot::Node GetCurveSdfCommand::execute(Database& database)
{
    std::shared_ptr<Asset> asset    = database.getProject().getAsset(assetGuid);
    auto                   curveSdf = std::dynamic_pointer_cast<CurveSdfAsset>(asset);
    if (!curveSdf)
    {
        return createErrorResponse("AssetNotFound", "CurveSdfAsset not found");
    }

    return createResponse({
      {        "assetGuid",                               assetGuid.toString() },
      {       "expression",             curveSdf->getFormula().getExpression() },
      {           "helper",                 curveSdf->getFormula().getHelper() },
      {  "samplesPerCurve",                     curveSdf->getSamplesPerCurve() },
      {      "smoothBlend",                         curveSdf->getSmoothBlend() },
      {          "padding",                             curveSdf->getPadding() },
      {       "smoothness",                          curveSdf->getSmoothness() },
      { "linkedCurveCount", curveSdf->countLinkedCurves(database.getProject()) }
    });
}
