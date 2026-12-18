#include "Snapshot/Details/General/GradientDetailsCollector.h"

#include "Database/Asset/GradientAsset.h"

#include <algorithm>
#include <utility>
#include <vector>

GradientDetailsCollector::GradientDetailsCollector() {}

GradientDetailsCollector::~GradientDetailsCollector() {}

void GradientDetailsCollector::populate(const Asset& asset, const Project&, Polyglot::Node& target) const
{
    const CADacomb::Interpolation::Gradient& grad = static_cast<const GradientAsset&>(asset).getGradient();
    target["stopCount"]                           = grad.getStops().size();
    target["interpolation"]                       = static_cast<int>(grad.getInterpolation());

    const int           count  = 48;
    double              minVal = 0.0;
    double              maxVal = 0.0;
    std::vector<double> raw;
    raw.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i)
    {
        double t   = static_cast<double>(i) / static_cast<double>(count - 1);
        double val = grad.evaluate(t);
        raw.push_back(val);
        if (i == 0)
        {
            minVal = val;
            maxVal = val;
        }
        else
        {
            minVal = std::min(minVal, val);
            maxVal = std::max(maxVal, val);
        }
    }

    double                      span = maxVal - minVal;
    std::vector<Polyglot::Node> samples;
    samples.reserve(raw.size());
    for (double val : raw)
    {
        double norm = (span > 1e-6) ? ((val - minVal) / span) : 0.5;
        samples.push_back(std::clamp(norm, 0.0, 1.0));
    }
    target["previewSamples"] = std::move(samples);
}
