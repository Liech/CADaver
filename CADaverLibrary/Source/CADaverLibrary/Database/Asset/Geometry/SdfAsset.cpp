#include "Database/Asset/Geometry/SdfAsset.h"

#include <stdexcept>

SdfAsset::SdfAsset() {}

SdfAsset::~SdfAsset() {}

std::string SdfAsset::getType() const
{
    return "Sdf";
}

size_t SdfAsset::getSizeInBytes() const
{
    const CADacomb::Formula& formula = sdf.getFormula();
    return sizeof(SdfAsset) + formula.getName().size() + formula.getExpression().size() + formula.getHelper().size();
}

const CADacomb::Sdf& SdfAsset::getSdf() const
{
    return sdf;
}

void SdfAsset::setSdf(const CADacomb::Sdf& newSdf)
{
    sdf = newSdf;
    markModified();
}

const CADacomb::Formula& SdfAsset::getFormula() const
{
    return sdf.getFormula();
}

void SdfAsset::setFormula(const CADacomb::Formula& newFormula)
{
    sdf.setFormula(newFormula);
    markModified();
}

const CADacomb::AABB3& SdfAsset::getAABB() const
{
    return sdf.getAABB();
}

void SdfAsset::setAABB(const CADacomb::AABB3& newAabb)
{
    sdf.setAABB(newAabb);
    markModified();
}

nlohmann::json SdfAsset::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json         json   = Asset::toJson(resourceStore);
    const CADacomb::AABB3& bounds = sdf.getAABB();

    json["AssetData"] = {
        {   "Version",                                                           1 },
        {   "Formula",                                   sdf.getFormula().toJson() },
        { "BoundsMin", { bounds.getMin().x, bounds.getMin().y, bounds.getMin().z } },
        { "BoundsMax", { bounds.getMax().x, bounds.getMax().y, bounds.getMax().z } }
    };
    return json;
}

void SdfAsset::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported SdfAsset version");
    }

    sdf.setFormula(CADacomb::Formula::fromJson(assetData.at("Formula")));

    const nlohmann::json& minJson = assetData.at("BoundsMin");
    const nlohmann::json& maxJson = assetData.at("BoundsMax");
    sdf.setAABB(CADacomb::AABB3(glm::dvec3(minJson.at(0).get<double>(), minJson.at(1).get<double>(), minJson.at(2).get<double>()),
                                glm::dvec3(maxJson.at(0).get<double>(), maxJson.at(1).get<double>(), maxJson.at(2).get<double>())));

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SdfAsset/DefaultStateAndModificationRevision")
{
    SdfAsset asset;
    CHECK(asset.getType() == "Sdf");
    CHECK(asset.getSizeInBytes() >= sizeof(SdfAsset));
    CHECK(asset.getFormula().getInputCount() == 3);
    CHECK(asset.getFormula().getOutputCount() == 1);

    size_t            rev0 = asset.getRevision();
    CADacomb::Formula f;
    f.setName("boxSdf");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - 0.25;");
    asset.setFormula(f);
    CHECK(asset.getRevision() > rev0);

    size_t rev1 = asset.getRevision();
    asset.setAABB(CADacomb::AABB3(glm::dvec3(-2.0), glm::dvec3(2.0)));
    CHECK(asset.getRevision() > rev1);
}

TEST_CASE("SdfAsset/JsonRoundTrip")
{
    SdfAsset original;
    original.setName("TorusField");

    CADacomb::Formula f;
    f.setName("sphereSdf");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float radius() { return 0.5; }");
    f.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - radius();");
    original.setFormula(f);
    original.setAABB(CADacomb::AABB3(glm::dvec3(-2.5, -1.5, -3.5), glm::dvec3(2.5, 1.5, 3.5)));

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);

    SdfAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "TorusField");
    CHECK(restored.getFormula().getName() == "sphereSdf");
    CHECK(restored.getFormula().getHelper() == "float radius() { return 0.5; }");
    CHECK(restored.getFormula().getExpression() == f.getExpression());
    CHECK(restored.getAABB().getMin().x == Catch::Approx(-2.5));
    CHECK(restored.getAABB().getMax().z == Catch::Approx(3.5));
}
#endif
