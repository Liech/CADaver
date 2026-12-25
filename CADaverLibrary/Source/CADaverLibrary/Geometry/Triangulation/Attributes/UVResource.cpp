#include "Geometry/Triangulation/Attributes/UVResource.h"
#include <cassert>
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"

#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Triangulation/Attributes/UVSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

UVResource::UVResource()
{
    addPort(std::make_unique<UVSourcePort>());
    syncPortMetrics();
}

UVResource::~UVResource() {}

std::string UVResource::getType() const
{
    return "UVResource";
}

std::string UVResource::getDescription() const
{
    return "Asset: UVResource\nPurpose: Per-face-corner UV coordinates. Provides texture coordinates for a matching TriangulationAsset via a UVSourcePort.";
}

void UVResource::syncPortMetrics()
{
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : getPorts())
    {
        if (auto uvPort = std::dynamic_pointer_cast<UVSourcePort>(port))
        {
            uvPort->setCornerCount(uvs.getCornerCount());
        }
    }
}

size_t UVResource::getSizeInBytes() const
{
    return sizeof(UVResource) + uvs.getCornerCount() * sizeof(glm::dvec2);
}

const CADacomb::Texture::TriangulationUVs& UVResource::getUVs() const
{
    return uvs;
}

CADacomb::Texture::TriangulationUVs& UVResource::getUVs()
{
    return uvs;
}

void UVResource::setUVs(const CADacomb::Texture::TriangulationUVs& newUVs)
{
    uvs = newUVs;
    syncPortMetrics();
    markModified();
}

nlohmann::json UVResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json uvArray = nlohmann::json::array();
    for (const glm::dvec2& uv : uvs.getAllUVs())
    {
        uvArray.push_back(uv.x);
        uvArray.push_back(uv.y);
    }

    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        { "Version",       1 },
        {     "uvs", uvArray }
    };
    return json;
}

void UVResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    const nlohmann::json& uvArray     = assetData.at("uvs");
    size_t                cornerCount = uvArray.size() / 2;
    uvs.resize(cornerCount);
    for (size_t i = 0; i < cornerCount; i++)
    {
        uvs.setUV(i, glm::dvec2(uvArray[i * 2].get<double>(), uvArray[i * 2 + 1].get<double>()));
    }

    syncPortMetrics();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("UVResource/TopologyCanConnectAndJsonRoundTrip")
{
    auto tri      = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = { glm::dvec3(0.0), glm::dvec3(1.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0) };
    tri->indices  = { 0, 1, 2 };
    TriangulationAsset triAsset;
    triAsset.setTriangulation(std::move(tri));

    UVResource                          uvRes;
    CADacomb::Texture::TriangulationUVs uvs;
    uvs.resize(3);
    uvs.setUV(0, glm::dvec2(0.0, 0.0));
    uvs.setUV(1, glm::dvec2(1.0, 0.0));
    uvs.setUV(2, glm::dvec2(0.5, 1.0));
    uvRes.setUVs(uvs);

    std::shared_ptr<CADacomb::SceneGraph::Port> uvPort;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& p : triAsset.getPorts())
    {
        if (p->getType() == "UV")
        {
            uvPort = p;
            break;
        }
    }
    REQUIRE(uvPort != nullptr);
    REQUIRE(uvRes.getPorts().size() == 1);
    CHECK(uvRes.getPorts()[0]->isCompatibleWith(*uvPort));

    UVResource                          wrongUvRes;
    CADacomb::Texture::TriangulationUVs wrongUvs;
    wrongUvs.resize(6);
    wrongUvRes.setUVs(wrongUvs);
    CHECK_FALSE(wrongUvRes.getPorts()[0]->isCompatibleWith(*uvPort));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = uvRes.toJson(store);

    UVResource restored;
    restored.fromJson(json, store);
    REQUIRE(restored.getUVs().getCornerCount() == 3);
    CHECK(restored.getUVs().getUV(2).x == Catch::Approx(0.5));
    CHECK(restored.getUVs().getUV(2).y == Catch::Approx(1.0));
}
#endif
