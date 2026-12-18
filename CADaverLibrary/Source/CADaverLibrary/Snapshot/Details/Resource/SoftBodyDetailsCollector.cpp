#include "Snapshot/Details/Resource/SoftBodyDetailsCollector.h"

#include "Database/Asset/Resource/SoftBodyResource.h"

SoftBodyDetailsCollector::SoftBodyDetailsCollector() {}

SoftBodyDetailsCollector::~SoftBodyDetailsCollector() {}

void SoftBodyDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& body = static_cast<const SoftBodyResource&>(asset);
    target["mode"]   = SoftBodyResource::modeToString(body.getMode());
    target["mass"]   = body.getMass();
}
