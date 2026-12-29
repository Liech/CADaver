#include "Resources/Gradient/ColorGradientAsset.h"
#include <cassert>
#include <functional>
#include <map>

#include "Resources/Gradient/ColorGradientSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

ColorGradientAsset::ColorGradientAsset()
{
    addPort(std::make_unique<ColorGradientSourcePort>());
}

ColorGradientAsset::~ColorGradientAsset() {}

std::string ColorGradientAsset::getType() const
{
    return "ColorGradient";
}

std::string ColorGradientAsset::getDescription() const
{
    return "Asset: ColorGradient\nPurpose: Color ramp. Wraps a color gradient (position to color) that can be linked to other assets.";
}

size_t ColorGradientAsset::getSizeInBytes() const
{
    size_t size = sizeof(ColorGradientAsset);
    size += getName().capacity();
    size += colorGradient.getStops().capacity() * sizeof(CADacomb::Interpolation::GradientStop<CADacomb::Interpolation::Color>);
    return size;
}

bool ColorGradientAsset::hasVisualRepresentation() const
{
    return false;
}

const CADacomb::Interpolation::ColorGradient& ColorGradientAsset::getColorGradient() const
{
    return colorGradient;
}

void ColorGradientAsset::setColorGradient(const CADacomb::Interpolation::ColorGradient& newColorGradient)
{
    colorGradient = newColorGradient;
    markModified();
}

nlohmann::json ColorGradientAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {       "Version",                      1 },
        { "ColorGradient", colorGradient.toJson() }
    };
    return json;
}

void ColorGradientAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    colorGradient = CADacomb::Interpolation::ColorGradient::fromJson(assetData.at("ColorGradient"));
    markModified();
}

Polyglot::Node ColorGradientAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getColorGradient"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(colorGradient.toJson()); });
    return Polyglot::Node(api);
}

std::string ColorGradientAsset::colorSpaceToString(CADacomb::Interpolation::ColorInterpolation space)
{
    switch (space)
    {
        case CADacomb::Interpolation::ColorInterpolation::LinearRGB:
            return "LinearRGB";
        case CADacomb::Interpolation::ColorInterpolation::SRGB:
            return "SRGB";
        case CADacomb::Interpolation::ColorInterpolation::HSV:
            return "HSV";
        case CADacomb::Interpolation::ColorInterpolation::HSL:
            return "HSL";
        case CADacomb::Interpolation::ColorInterpolation::Oklab:
            return "Oklab";
        case CADacomb::Interpolation::ColorInterpolation::Oklch:
            return "Oklch";
    }
    return "Oklab";
}

CADacomb::Interpolation::ColorInterpolation ColorGradientAsset::colorSpaceFromString(const std::string& value)
{
    if (value == "LinearRGB")
    {
        return CADacomb::Interpolation::ColorInterpolation::LinearRGB;
    }
    if (value == "SRGB")
    {
        return CADacomb::Interpolation::ColorInterpolation::SRGB;
    }
    if (value == "HSV")
    {
        return CADacomb::Interpolation::ColorInterpolation::HSV;
    }
    if (value == "HSL")
    {
        return CADacomb::Interpolation::ColorInterpolation::HSL;
    }
    if (value == "Oklab")
    {
        return CADacomb::Interpolation::ColorInterpolation::Oklab;
    }
    if (value == "Oklch")
    {
        return CADacomb::Interpolation::ColorInterpolation::Oklch;
    }
    throw std::invalid_argument("Unknown color space: " + value);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ColorGradientAsset/JsonRoundTrip")
{
    CADacomb::Interpolation::ColorGradient grad;
    grad.setInterpolation(CADacomb::Interpolation::InterpolationCurve::MonotoneCubic);
    grad.setColorSpace(CADacomb::Interpolation::ColorInterpolation::Oklch);
    grad.addStop(0.0, CADacomb::Interpolation::Color::fromSRGB(0.1f, 0.2f, 0.8f, 1.0f));
    grad.addStop(1.0, CADacomb::Interpolation::Color::fromSRGB(0.95f, 0.75f, 0.2f, 1.0f));

    ColorGradientAsset original;
    original.setName("BoneTint");
    original.setColorGradient(grad);

    CHECK(original.getType() == "ColorGradient");
    CHECK_FALSE(original.hasVisualRepresentation());
    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = original.getPorts();
    REQUIRE(ports.size() == 1);
    CHECK(ports[0]->getClassName() == "ColorGradientSourcePort");
    CHECK(ports[0]->getMaxAttachments() == 0);
    CHECK(ports[0]->getMaxLinks() > 0);
    CHECK(original.getColorGradient().getStops().size() == 2);
    CHECK(original.getSizeInBytes() > sizeof(ColorGradientAsset));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    ColorGradientAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "BoneTint");
    CHECK(restored.getColorGradient().getInterpolation() == CADacomb::Interpolation::InterpolationCurve::MonotoneCubic);
    CHECK(restored.getColorGradient().getColorSpace() == CADacomb::Interpolation::ColorInterpolation::Oklch);
    REQUIRE(restored.getColorGradient().getStops().size() == 2);
    CHECK(restored.getColorGradient().evaluate(0.5).r == Catch::Approx(original.getColorGradient().evaluate(0.5).r));
}
#endif
