#include "Geometry/Sdf/CurveSdfDetailsCollector.h"

#include "Core/Database/Database.h"
#include "Core/Database/Project.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/SdfDetailsCollector.h"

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
    SdfDetailsCollector::populateBindings(curveSdf, database, target);
}
