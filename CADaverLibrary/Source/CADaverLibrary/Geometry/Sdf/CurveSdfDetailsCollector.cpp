#include "Geometry/Sdf/CurveSdfDetailsCollector.h"

#include "Core/Database/Database.h"
#include "Core/Database/Project.h"
#include "Geometry/Sdf/Commands/GetSdfBindingsCommand.h"
#include "Geometry/Sdf/CurveSdfAsset.h"

#include <vector>

CurveSdfDetailsCollector::CurveSdfDetailsCollector() {}

CurveSdfDetailsCollector::~CurveSdfDetailsCollector() {}

void CurveSdfDetailsCollector::populate(const Asset& asset, const Project& project, Polyglot::Node& target) const
{
    const auto& curveSdf       = static_cast<const CurveSdfAsset&>(asset);
    target["expression"]       = curveSdf.getFormula().getExpression();
    target["samplesPerCurve"]  = curveSdf.getSamplesPerCurve();
    target["linkedCurveCount"] = curveSdf.countLinkedCurves(project);
}

void CurveSdfDetailsCollector::populate(const Asset& asset, const Database& database, Polyglot::Node& target) const
{
    const auto& curveSdf = static_cast<const CurveSdfAsset&>(asset);
    populate(asset, database.getProject(), target);

    CADacomb::Sdf   resolvedSdf    = curveSdf.resolveSdf(database.getProject(), database.getCurrentTime());
    CADacomb::AABB3 combinedBounds = resolvedSdf.getAABB();
    Polyglot::Node  serialized     = GetSdfBindingsCommand::serializeSdfInputs(resolvedSdf);

    std::vector<Polyglot::Node> boundsMin = { Polyglot::Node(combinedBounds.getMin().x), Polyglot::Node(combinedBounds.getMin().y), Polyglot::Node(combinedBounds.getMin().z) };
    std::vector<Polyglot::Node> boundsMax = { Polyglot::Node(combinedBounds.getMax().x), Polyglot::Node(combinedBounds.getMax().y), Polyglot::Node(combinedBounds.getMax().z) };

    const CADacomb::Formula& resolvedFormula = resolvedSdf.getFormula();
    Polyglot::Node           formulaNode({
      {        "name",                          resolvedFormula.getName() },
      {      "helper",                        resolvedFormula.getHelper() },
      {  "expression",                    resolvedFormula.getExpression() },
      {  "inputCount",  static_cast<int>(resolvedFormula.getInputCount()) },
      { "outputCount", static_cast<int>(resolvedFormula.getOutputCount()) }
    });

    target["formula"]           = formulaNode;
    target["combinedBoundsMin"] = boundsMin;
    target["combinedBoundsMax"] = boundsMax;
    target["numbers"]           = serialized["numbers"];
    target["gradients"]         = serialized["gradients"];
    target["sdfChildren"]       = serialized["sdfChildren"];
    if (serialized.contains("curveData"))
    {
        target["curveData"] = serialized["curveData"];
    }
}
