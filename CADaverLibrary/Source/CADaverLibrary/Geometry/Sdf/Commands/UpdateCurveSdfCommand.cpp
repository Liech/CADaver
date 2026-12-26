#include "Geometry/Sdf/Commands/UpdateCurveSdfCommand.h"

#include "Core/Database/Database.h"
#include "Geometry/Sdf/CurveSdfAsset.h"

UpdateCurveSdfCommand::UpdateCurveSdfCommand() {}

UpdateCurveSdfCommand::~UpdateCurveSdfCommand() {}

std::string UpdateCurveSdfCommand::getType() const
{
    return "UpdateCurveSdf";
}

int UpdateCurveSdfCommand::getVersion() const
{
    return 1;
}

std::string UpdateCurveSdfCommand::getDescription() const
{
    return "Command: UpdateCurveSdf\n"
           "Version: 1\n"
           "Purpose: Updates formula and parameters of a CurveSdfAsset.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateCurveSdf\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>,\n"
           "  \"expression\": <string>,\n"
           "  \"helper\": <string>,\n"
           "  \"samplesPerCurve\": <size_t>,\n"
           "  \"smoothBlend\": <double>,\n"
           "  \"padding\": <double>\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"UpdateCurveSdf\",\n"
           "  \"version\": 1,\n"
           "  \"assetGuid\": <string>\n"
           "}";
}

bool UpdateCurveSdfCommand::isReadOnly() const
{
    return false;
}

void UpdateCurveSdfCommand::setInput(const Polyglot::Node& input)
{
    assetGuid       = CADacomb::GUID(input["assetGuid"].asString());
    expression      = input["expression"].asString();
    helper          = input["helper"].asString();
    samplesPerCurve = input["samplesPerCurve"].asSize();
    smoothBlend     = input["smoothBlend"].asDouble();
    padding         = input["padding"].asDouble();
    smoothness      = input["smoothness"].asDouble();
}

Polyglot::Node UpdateCurveSdfCommand::execute(Database& database)
{
    auto curveSdf = std::dynamic_pointer_cast<CurveSdfAsset>(database.getProject().getAsset(assetGuid));
    if (!curveSdf)
    {
        return createErrorResponse("AssetNotFound", "CurveSdfAsset not found");
    }

    prevExpression      = curveSdf->getFormula().getExpression();
    prevHelper          = curveSdf->getFormula().getHelper();
    prevSamplesPerCurve = curveSdf->getSamplesPerCurve();
    prevSmoothBlend     = curveSdf->getSmoothBlend();
    prevPadding         = curveSdf->getPadding();
    prevSmoothness      = curveSdf->getSmoothness();

    CADacomb::Formula formula = curveSdf->getFormula();
    formula.setExpression(expression);
    formula.setHelper(helper);
    curveSdf->setFormula(formula);
    curveSdf->setSamplesPerCurve(samplesPerCurve);
    curveSdf->setSmoothBlend(smoothBlend);
    curveSdf->setPadding(padding);
    curveSdf->setSmoothness(smoothness);
    executed = true;

    return createResponse({
      { "assetGuid", assetGuid.toString() }
    });
}

bool UpdateCurveSdfCommand::isUndoable() const
{
    return executed;
}

void UpdateCurveSdfCommand::undo(Database& database)
{
    auto curveSdf = std::dynamic_pointer_cast<CurveSdfAsset>(database.getProject().getAsset(assetGuid));
    if (curveSdf)
    {
        CADacomb::Formula formula = curveSdf->getFormula();
        formula.setExpression(prevExpression);
        formula.setHelper(prevHelper);
        curveSdf->setFormula(formula);
        curveSdf->setSamplesPerCurve(prevSamplesPerCurve);
        curveSdf->setSmoothBlend(prevSmoothBlend);
        curveSdf->setPadding(prevPadding);
        curveSdf->setSmoothness(prevSmoothness);
    }
}

void UpdateCurveSdfCommand::redo(Database& database)
{
    auto curveSdf = std::dynamic_pointer_cast<CurveSdfAsset>(database.getProject().getAsset(assetGuid));
    if (curveSdf)
    {
        CADacomb::Formula formula = curveSdf->getFormula();
        formula.setExpression(expression);
        formula.setHelper(helper);
        curveSdf->setFormula(formula);
        curveSdf->setSamplesPerCurve(samplesPerCurve);
        curveSdf->setSmoothBlend(smoothBlend);
        curveSdf->setPadding(padding);
        curveSdf->setSmoothness(smoothness);
    }
}

size_t UpdateCurveSdfCommand::getUndoSize() const
{
    return sizeof(UpdateCurveSdfCommand) + expression.size() + helper.size() + prevExpression.size() + prevHelper.size();
}
