#include "Geometry/Sdf/CurveSdfDetailsCollector.h"

#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Core/Database/Project.h"

CurveSdfDetailsCollector::CurveSdfDetailsCollector() {}

CurveSdfDetailsCollector::~CurveSdfDetailsCollector() {}

void CurveSdfDetailsCollector::populate(const Asset& asset, const Project& project, Polyglot::Node& target) const
{
    const auto& curveSdf       = static_cast<const CurveSdfAsset&>(asset);
    target["expression"]       = curveSdf.getFormula().getExpression();
    target["samplesPerCurve"]  = curveSdf.getSamplesPerCurve();
    target["linkedCurveCount"] = curveSdf.countLinkedCurves(project);
}
