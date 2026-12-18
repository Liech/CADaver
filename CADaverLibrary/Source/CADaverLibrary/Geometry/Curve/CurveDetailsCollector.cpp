#include "Geometry/Curve/CurveDetailsCollector.h"

#include "Geometry/Curve/CurveAsset.h"

CurveDetailsCollector::CurveDetailsCollector() {}

CurveDetailsCollector::~CurveDetailsCollector() {}

void CurveDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& curveAsset      = static_cast<const CurveAsset&>(asset);
    target["curveKind"]         = CurveAsset::KindToString(curveAsset.getCurveKind());
    target["controlPointCount"] = curveAsset.getControlPoints().size();
    target["closed"]            = curveAsset.isClosed();
}
