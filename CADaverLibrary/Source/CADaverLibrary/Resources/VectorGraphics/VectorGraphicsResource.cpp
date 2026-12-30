#include "Resources/VectorGraphics/VectorGraphicsResource.h"

#include "CADacomb/Core/Binary/Storage/ResourceStore.h"
#include "CADacomb/Geometry/VectorGraphics/Svg/SvgReader.h"
#include "CADacomb/Geometry/VectorGraphics/Svg/SvgWriter.h"
#include "Region/Ports/PlanarSourcePort.h"

#include <cassert>
#include <map>
#include <vector>

VectorGraphicsResource::VectorGraphicsResource()
  : vectorGraphics(std::make_shared<CADacomb::VectorGraphics::VectorGraphics>())
{
    addPort(std::make_unique<PlanarSourcePort>());
}

VectorGraphicsResource::~VectorGraphicsResource() {}

std::string VectorGraphicsResource::getType() const
{
    return "VectorGraphicsResource";
}

std::string VectorGraphicsResource::getDescription() const
{
    return "Asset: VectorGraphicsResource\nPurpose: 2D vector graphics document. Spatially independent resource placed in 2D via RectRegionAsset (PlanarSourcePort).";
}

const CADacomb::VectorGraphics::VectorGraphics& VectorGraphicsResource::getVectorGraphics() const
{
    return *vectorGraphics;
}

CADacomb::VectorGraphics::VectorGraphics& VectorGraphicsResource::getVectorGraphics()
{
    return *vectorGraphics;
}

void VectorGraphicsResource::setVectorGraphics(std::shared_ptr<CADacomb::VectorGraphics::VectorGraphics> document)
{
    vectorGraphics = std::move(document);
    markModified();
}

size_t VectorGraphicsResource::getSizeInBytes() const
{
    size_t total = sizeof(VectorGraphicsResource);
    if (vectorGraphics)
    {
        total += vectorGraphics->getByteSize();
    }
    return total;
}

Polyglot::Node VectorGraphicsResource::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    return Polyglot::Node(api);
}

nlohmann::json VectorGraphicsResource::toJson(CADacomb::ResourceStore& resourceStore) const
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
        {     "Version",           1 },
        { "ResourceKey", resourceKey }
    };
    return json;
}

void VectorGraphicsResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    std::string          resourceKey = assetData.at("ResourceKey").get<std::string>();
    std::vector<uint8_t> bytes       = resourceStore.read(resourceKey);
    std::string          svgContent(bytes.begin(), bytes.end());
    vectorGraphics = std::make_shared<CADacomb::VectorGraphics::VectorGraphics>(CADacomb::VectorGraphics::SvgReader::loadFromString(svgContent));

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("VectorGraphicsResource/PortsAndJsonRoundTrip")
{
    VectorGraphicsResource original;
    original.setName("LogoSvg");
    CHECK(original.getType() == "VectorGraphicsResource");

    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = original.getPorts();
    REQUIRE(ports.size() == 1);
    CHECK(ports[0]->getClassName() == "PlanarSourcePort");
    CHECK(ports[0]->getType() == "Planar");
    CHECK(ports[0]->getMaxAttachments() == 0);

    auto doc = std::make_shared<CADacomb::VectorGraphics::VectorGraphics>(
      CADacomb::VectorGraphics::SvgReader::loadFromString(R"(<svg viewBox="0 0 200 100"><rect x="0" y="0" width="200" height="100"/></svg>)"));
    original.setVectorGraphics(doc);
    CHECK_FALSE(original.getVectorGraphics().isEmpty());
    CHECK(original.getSizeInBytes() > sizeof(VectorGraphicsResource));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".svg"));

    VectorGraphicsResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "LogoSvg");
    CHECK_FALSE(restored.getVectorGraphics().isEmpty());
}
#endif
