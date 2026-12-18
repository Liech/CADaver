#include "Snapshot/Details/General/ColorGradientDetailsCollector.h"

#include "Database/Asset/ColorGradientAsset.h"

#include <utility>
#include <vector>

ColorGradientDetailsCollector::ColorGradientDetailsCollector() {}

ColorGradientDetailsCollector::~ColorGradientDetailsCollector() {}

void ColorGradientDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const CADacomb::Interpolation::ColorGradient& grad = static_cast<const ColorGradientAsset&>(asset).getColorGradient();
    target["stopCount"]                                = grad.getStops().size();
    target["interpolation"]                            = static_cast<int>(grad.getInterpolation());
    target["colorSpace"]                               = static_cast<int>(grad.getColorSpace());

    const int                   count = 48;
    std::vector<Polyglot::Node> colors;
    colors.reserve(static_cast<size_t>(count) + 1);
    for (int i = 0; i <= count; ++i)
    {
        double    t    = static_cast<double>(i) / static_cast<double>(count);
        glm::vec4 srgb = grad.evaluate(t).toSRGB();
        colors.push_back(std::vector<Polyglot::Node>{ srgb.r, srgb.g, srgb.b, 1.0f });
    }
    target["previewColors"] = std::move(colors);
}
