#include "Resources/Material/MaterialDetailsCollector.h"

#include "Resources/Material/MaterialResource.h"

#include <vector>

MaterialDetailsCollector::MaterialDetailsCollector() {}

MaterialDetailsCollector::~MaterialDetailsCollector() {}

void MaterialDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto&      material = static_cast<const MaterialResource&>(asset);
    const glm::vec3& color    = material.getColor();
    target["color"]           = std::vector<Polyglot::Node>{ color.r, color.g, color.b };
    target["index"]           = static_cast<int>(material.getIndex());
}
