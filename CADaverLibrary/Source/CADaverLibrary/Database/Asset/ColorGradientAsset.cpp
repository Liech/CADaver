#include "Database/Asset/ColorGradientAsset.h"

#include "Database/Port/Gradient/ColorGradientSourcePort.h"

#include <stdexcept>

ColorGradientAsset::ColorGradientAsset() {}

ColorGradientAsset::~ColorGradientAsset() {}

std::string ColorGradientAsset::getType() const
{
    return "ColorGradient";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ColorGradientAsset::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports;
    ports.push_back(std::make_unique<ColorGradientSourcePort>());
    return ports;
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
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported ColorGradientAsset version");
    }

    colorGradient = CADacomb::Interpolation::ColorGradient::fromJson(assetData.at("ColorGradient"));
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Binary/Storage/MemoryResourceStore.h"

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
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = original.createPorts();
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
