#include "Geometry/Curve/SplitCurveDetailsCollector.h"

#include "Geometry/Curve/SplitCurveAsset.h"
#include "Core/Database/Project.h"

#include <vector>

SplitCurveDetailsCollector::SplitCurveDetailsCollector() {}

SplitCurveDetailsCollector::~SplitCurveDetailsCollector() {}

void SplitCurveDetailsCollector::populate(const Asset& asset, const Project& project, Polyglot::Node& target) const
{
    const auto&                               splitCurveAsset = static_cast<const SplitCurveAsset&>(asset);
    std::vector<CADacomb::CAD::SplineSampler> evaluated       = splitCurveAsset.evaluateCurves(project);
    target["mode"]                                            = static_cast<int>(splitCurveAsset.getSplitMode());
    target["modeName"]                                        = SplitCurveAsset::modeToString(splitCurveAsset.getSplitMode());
    target["count"]                                           = splitCurveAsset.getCount();
    target["distance"]                                        = splitCurveAsset.getDistance();
    target["outputCurveCount"]                                = evaluated.size();
    target["inputSignature"]                                  = static_cast<size_t>(splitCurveAsset.computeInputSignature(project) & 0x7FFFFFFFFFFFFFFFULL);
}
