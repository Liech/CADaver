#include "Resources/VectorGraphics/VectorGraphicsAsset.h"
#include "CADacomb/Core/Binary/Storage/ResourceStore.h"
#include "CADacomb/Geometry/VectorGraphics/Data/VectorBounds.h"
#include <cassert>
#include <functional>
#include <map>

#include "CADacomb/Geometry/VectorGraphics/Svg/SvgReader.h"
#include "CADacomb/Geometry/VectorGraphics/Svg/SvgWriter.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

VectorGraphicsAsset::VectorGraphicsAsset()
  : vectorGraphics(std::make_shared<CADacomb::VectorGraphics::VectorGraphics>())
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);
}

VectorGraphicsAsset::~VectorGraphicsAsset() {}

std::string VectorGraphicsAsset::getType() const
{
    return "VectorGraphics";
}

std::string VectorGraphicsAsset::getDescription() const
{
    return "Asset: VectorGraphics\nPurpose: 2D vector graphics document. Holds a 2D vector graphics document that is placed in 3D space via the asset transformation.";
}

const CADacomb::VectorGraphics::VectorGraphics& VectorGraphicsAsset::getVectorGraphics() const
{
    return *vectorGraphics;
}

CADacomb::VectorGraphics::VectorGraphics& VectorGraphicsAsset::getVectorGraphics()
{
    return *vectorGraphics;
}

void VectorGraphicsAsset::setVectorGraphics(std::shared_ptr<CADacomb::VectorGraphics::VectorGraphics> document)
{
    vectorGraphics = std::move(document);
    if (vectorGraphics)
    {
        glm::dvec2 docSize(0.0, 0.0);
        if (vectorGraphics->hasViewBox())
        {
            docSize = vectorGraphics->getViewBoxSize();
        }
        else
        {
            CADacomb::VectorGraphics::VectorBounds bounds = vectorGraphics->computeBounds();
            if (bounds.isValid())
            {
                docSize = bounds.getSize();
            }
        }

        if (docSize.x > 1e-9 && docSize.y > 1e-9)
        {
            double aspect = docSize.x / docSize.y;
            worldSize     = glm::dvec2(aspect, 1.0);
        }
    }
    markModified();
}

const glm::dvec2& VectorGraphicsAsset::getWorldSize() const
{
    return worldSize;
}

void VectorGraphicsAsset::setWorldSize(const glm::dvec2& size)
{
    worldSize = size;
    markModified();
}

size_t VectorGraphicsAsset::getSizeInBytes() const
{
    size_t total = sizeof(VectorGraphicsAsset);
    if (vectorGraphics)
    {
        total += vectorGraphics->getByteSize();
    }
    return total;
}

Polyglot::Node VectorGraphicsAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getWorldSize"] =
      std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(nlohmann::json::array({ worldSize.x, worldSize.y })); });
    return Polyglot::Node(api);
}

nlohmann::json VectorGraphicsAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    std::string resourceKey;
    if (vectorGraphics && (!vectorGraphics->isEmpty() || vectorGraphics->hasViewBox()))
    {
        std::string          svgContent = CADacomb::VectorGraphics::SvgWriter::saveToString(*vectorGraphics);
        std::vector<uint8_t> bytes(svgContent.begin(), svgContent.end());
        resourceKey = resourceStore.write(getId().toString() + ".svg", bytes);
    }

    json["AssetData"] = {
        {     "Version",                            1 },
        { "ResourceKey",                  resourceKey },
        {   "WorldSize", { worldSize.x, worldSize.y } }
    };
    return json;
}

void VectorGraphicsAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    std::string          resourceKey = assetData.at("ResourceKey").get<std::string>();
    std::vector<uint8_t> bytes       = resourceStore.read(resourceKey);
    std::string          svgContent(bytes.begin(), bytes.end());
    vectorGraphics = std::make_shared<CADacomb::VectorGraphics::VectorGraphics>(CADacomb::VectorGraphics::SvgReader::loadFromString(svgContent));

    const nlohmann::json& sizeJson = assetData.at("WorldSize");
    worldSize                      = glm::dvec2(sizeJson.at(0).get<double>(), sizeJson.at(1).get<double>());

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("VectorGraphicsAsset/PropertiesAndAspectRatio")
{
    VectorGraphicsAsset asset;
    CHECK(asset.getType() == "VectorGraphics");

    auto doc = std::make_shared<CADacomb::VectorGraphics::VectorGraphics>(
      CADacomb::VectorGraphics::SvgReader::loadFromString(R"(<svg viewBox="0 0 200 100"><rect x="0" y="0" width="200" height="100"/></svg>)"));
    asset.setVectorGraphics(doc);

    CHECK_FALSE(asset.getVectorGraphics().isEmpty());
    CHECK(asset.getWorldSize().x == Catch::Approx(2.0));
    CHECK(asset.getWorldSize().y == Catch::Approx(1.0));
    CHECK(asset.getSizeInBytes() > sizeof(VectorGraphicsAsset));
}

TEST_CASE("VectorGraphicsAsset/JsonRoundTripWithResourceStore")
{
    VectorGraphicsAsset original;
    original.setName("LogoSvg");
    auto doc = std::make_shared<CADacomb::VectorGraphics::VectorGraphics>(
      CADacomb::VectorGraphics::SvgReader::loadFromString(R"(<svg viewBox="0 0 200 100"><rect x="0" y="0" width="200" height="100"/></svg>)"));
    original.setVectorGraphics(doc);
    original.setWorldSize(glm::dvec2(4.0, 2.0));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".svg"));

    VectorGraphicsAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "LogoSvg");
    CHECK_FALSE(restored.getVectorGraphics().isEmpty());
    CHECK(restored.getWorldSize().x == Catch::Approx(4.0));
    CHECK(restored.getWorldSize().y == Catch::Approx(2.0));
}
#endif
