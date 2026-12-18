#include "Geometry/Sdf/SdfDetailsCollector.h"

#include "Geometry/Sdf/SdfAsset.h"

SdfDetailsCollector::SdfDetailsCollector() {}

SdfDetailsCollector::~SdfDetailsCollector() {}

void SdfDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& sdfAsset = static_cast<const SdfAsset&>(asset);
    target["expression"] = sdfAsset.getSdf().getFormula().getExpression();
}
