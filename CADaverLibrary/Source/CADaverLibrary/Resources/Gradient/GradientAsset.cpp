#include "Resources/Gradient/GradientAsset.h"
#include <cassert>
#include <functional>
#include <map>

#include "Resources/Gradient/GradientSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

GradientAsset::GradientAsset()
{
    addPort(std::make_unique<GradientSourcePort>());
}

GradientAsset::~GradientAsset() {}

std::string GradientAsset::getType() const
{
    return "Gradient";
}

std::string GradientAsset::getDescription() const
{
    return "Asset: Gradient\nPurpose: Scalar gradient curve. Wraps a scalar gradient (position to value) that can be linked as an input to other assets, e.g. SDFs or split curves.";
}

size_t GradientAsset::getSizeInBytes() const
{
    size_t size = sizeof(GradientAsset);
    size += getName().capacity();
    size += gradient.getStops().capacity() * sizeof(CADacomb::Interpolation::GradientStop<double>);
    return size;
}

bool GradientAsset::hasVisualRepresentation() const
{
    return false;
}

const CADacomb::Interpolation::Gradient& GradientAsset::getGradient() const
{
    return gradient;
}

void GradientAsset::setGradient(const CADacomb::Interpolation::Gradient& newGradient)
{
    gradient = newGradient;
    markModified();
}

nlohmann::json GradientAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {  "Version",                 1 },
        { "Gradient", gradient.toJson() }
    };
    return json;
}

void GradientAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    gradient = CADacomb::Interpolation::Gradient::fromJson(assetData.at("Gradient"));
    markModified();
}

Polyglot::Node GradientAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getGradient"]                        = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(gradient.toJson()); });
    return Polyglot::Node(api);
}

std::string GradientAsset::interpolationToString(CADacomb::Interpolation::InterpolationCurve curve)
{
    switch (curve)
    {
        case CADacomb::Interpolation::InterpolationCurve::Step:
            return "Step";
        case CADacomb::Interpolation::InterpolationCurve::Linear:
            return "Linear";
        case CADacomb::Interpolation::InterpolationCurve::Smoothstep:
            return "Smoothstep";
        case CADacomb::Interpolation::InterpolationCurve::Smootherstep:
            return "Smootherstep";
        case CADacomb::Interpolation::InterpolationCurve::EaseIn:
            return "EaseIn";
        case CADacomb::Interpolation::InterpolationCurve::EaseOut:
            return "EaseOut";
        case CADacomb::Interpolation::InterpolationCurve::EaseInOut:
            return "EaseInOut";
        case CADacomb::Interpolation::InterpolationCurve::MonotoneCubic:
            return "MonotoneCubic";
        case CADacomb::Interpolation::InterpolationCurve::CatmullRom:
            return "CatmullRom";
    }
    return "Linear";
}

CADacomb::Interpolation::InterpolationCurve GradientAsset::interpolationFromString(const std::string& value)
{
    if (value == "Step")
    {
        return CADacomb::Interpolation::InterpolationCurve::Step;
    }
    if (value == "Linear")
    {
        return CADacomb::Interpolation::InterpolationCurve::Linear;
    }
    if (value == "Smoothstep")
    {
        return CADacomb::Interpolation::InterpolationCurve::Smoothstep;
    }
    if (value == "Smootherstep")
    {
        return CADacomb::Interpolation::InterpolationCurve::Smootherstep;
    }
    if (value == "EaseIn")
    {
        return CADacomb::Interpolation::InterpolationCurve::EaseIn;
    }
    if (value == "EaseOut")
    {
        return CADacomb::Interpolation::InterpolationCurve::EaseOut;
    }
    if (value == "EaseInOut")
    {
        return CADacomb::Interpolation::InterpolationCurve::EaseInOut;
    }
    if (value == "MonotoneCubic")
    {
        return CADacomb::Interpolation::InterpolationCurve::MonotoneCubic;
    }
    if (value == "CatmullRom")
    {
        return CADacomb::Interpolation::InterpolationCurve::CatmullRom;
    }
    throw std::invalid_argument("Unknown interpolation curve: " + value);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("GradientAsset/JsonRoundTrip")
{
    CADacomb::Interpolation::Gradient grad;
    grad.setInterpolation(CADacomb::Interpolation::InterpolationCurve::Smoothstep);
    grad.addStop(0.0, 0.25);
    grad.addStop(0.5, 1.0);
    grad.addStop(1.0, 0.1);

    GradientAsset original;
    original.setName("SpineRadius");
    original.setGradient(grad);

    CHECK(original.getType() == "Gradient");
    CHECK_FALSE(original.hasVisualRepresentation());
    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = original.getPorts();
    REQUIRE(ports.size() == 1);
    CHECK(ports[0]->getClassName() == "GradientSourcePort");
    CHECK(ports[0]->getMaxAttachments() == 0);
    CHECK(ports[0]->getMaxLinks() > 0);
    CHECK(original.getGradient().getStops().size() == 3);
    CHECK(original.getSizeInBytes() > sizeof(GradientAsset));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    GradientAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "SpineRadius");
    CHECK(restored.getGradient().getInterpolation() == CADacomb::Interpolation::InterpolationCurve::Smoothstep);
    REQUIRE(restored.getGradient().getStops().size() == 3);
    CHECK(restored.getGradient().evaluate(0.5) == Catch::Approx(1.0));
}
#endif
