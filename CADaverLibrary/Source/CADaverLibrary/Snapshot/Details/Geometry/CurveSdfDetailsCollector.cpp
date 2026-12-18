#include "Snapshot/Details/Geometry/CurveSdfDetailsCollector.h"

#include "Database/Asset/Geometry/CurveSdfAsset.h"
#include "Database/Project.h"

CurveSdfDetailsCollector::CurveSdfDetailsCollector() {}

CurveSdfDetailsCollector::~CurveSdfDetailsCollector() {}

void CurveSdfDetailsCollector::populate(const Asset& asset, const Project& project, Polyglot::Node& target) const
{
    const auto& curveSdf       = static_cast<const CurveSdfAsset&>(asset);
    target["expression"]       = curveSdf.getFormula().getExpression();
    target["samplesPerCurve"]  = curveSdf.getSamplesPerCurve();
    target["linkedCurveCount"] = curveSdf.countLinkedCurves(project);
}
