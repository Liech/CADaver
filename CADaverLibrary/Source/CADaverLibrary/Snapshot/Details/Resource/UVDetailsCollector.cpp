#include "Snapshot/Details/Resource/UVDetailsCollector.h"

#include "Database/Asset/Resource/UVResource.h"

UVDetailsCollector::UVDetailsCollector() {}

UVDetailsCollector::~UVDetailsCollector() {}

void UVDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& uvResource  = static_cast<const UVResource&>(asset);
    size_t      cornerCount = uvResource.getUVs().getCornerCount();
    target["cornerCount"]   = cornerCount;
    target["triangleCount"] = cornerCount / 3;
}
