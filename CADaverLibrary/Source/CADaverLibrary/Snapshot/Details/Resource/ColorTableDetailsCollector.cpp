#include "Snapshot/Details/Resource/ColorTableDetailsCollector.h"

#include "Database/Asset/Resource/ColorTableResource.h"

#include <algorithm>
#include <utility>
#include <vector>

ColorTableDetailsCollector::ColorTableDetailsCollector() {}

ColorTableDetailsCollector::~ColorTableDetailsCollector() {}

void ColorTableDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const auto& colorTable = static_cast<const ColorTableResource&>(asset).getColorTable();
    size_t      total      = colorTable.getSize();
    target["colorCount"]   = total;

    size_t                      maxPreview = std::min<size_t>(total, 16);
    std::vector<Polyglot::Node> swatches;
    swatches.reserve(maxPreview);
    for (size_t i = 0; i < maxPreview; ++i)
    {
        glm::vec4 srgb = colorTable.getColor(i).toSRGB();
        swatches.push_back(std::vector<Polyglot::Node>{ srgb.r, srgb.g, srgb.b, 1.0f });
    }
    target["previewSwatches"] = std::move(swatches);
}
