#include "Snapshot/Details/Geometry/SdfDetailsCollector.h"

#include "Database/Asset/Geometry/SdfAsset.h"

SdfDetailsCollector::SdfDetailsCollector() {}

SdfDetailsCollector::~SdfDetailsCollector() {}

void SdfDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& sdfAsset = static_cast<const SdfAsset&>(asset);
    target["expression"] = sdfAsset.getSdf().getFormula().getExpression();
}
