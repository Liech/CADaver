#include "Snapshot/Details/General/ConstantNumberDetailsCollector.h"

#include "Database/Asset/Number/ConstantNumberAsset.h"

ConstantNumberDetailsCollector::ConstantNumberDetailsCollector() {}

ConstantNumberDetailsCollector::~ConstantNumberDetailsCollector() {}

void ConstantNumberDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& numberAsset = static_cast<const ConstantNumberAsset&>(asset);
    target["value"]         = numberAsset.getValue();
}
