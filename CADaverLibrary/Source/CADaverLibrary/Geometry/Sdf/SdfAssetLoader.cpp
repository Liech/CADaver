#include "Geometry/Sdf/SdfAssetLoader.h"

#include "CADacomb/Math/Formula/Formula.h"
#include "Core/Utility/IOValueGrabber.h"
#include "Geometry/Sdf/SdfResource.h"
#include "Region/BoxRegionAsset.h"

#include <cassert>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <vector>

SdfAssetLoader::SdfAssetLoader() {}

SdfAssetLoader::~SdfAssetLoader() {}

std::shared_ptr<Asset> SdfAssetLoader::load(const std::string& name, const Polyglot::Node& source) const
{
    std::vector<std::shared_ptr<Asset>> bundle = loadBundle(name, source);
    if (bundle.empty())
    {
        return nullptr;
    }
    return bundle.front();
}

std::vector<std::shared_ptr<Asset>> SdfAssetLoader::loadBundle(const std::string& name, const Polyglot::Node& source) const
{
    std::vector<uint8_t> bytes = IOValueGrabber::grabBytes(source);
    if (bytes.empty())
    {
        return {};
    }

    nlohmann::json json = nlohmann::json::parse(bytes.begin(), bytes.end());
    assert(json.at("Version").get<int>() == 1);

    CADacomb::Formula formula = CADacomb::Formula::fromJson(json.at("Formula"));

    const nlohmann::json& minJson = json.at("BoundsMin");
    const nlohmann::json& maxJson = json.at("BoundsMax");
    CADacomb::AABB3       bounds(glm::dvec3(minJson.at(0).get<double>(), minJson.at(1).get<double>(), minJson.at(2).get<double>()),
                                 glm::dvec3(maxJson.at(0).get<double>(), maxJson.at(1).get<double>(), maxJson.at(2).get<double>()));

    auto boxRegion = std::make_shared<BoxRegionAsset>();
    boxRegion->setName(name);
    boxRegion->setBounds(bounds);

    auto resource = std::make_shared<SdfResource>();
    resource->setName(name);
    resource->setFormula(formula);
    return { boxRegion, resource };
}
