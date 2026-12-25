#include "Core/Database/Asset.h"
#include <cassert>
#include "CADacomb/Scene/SceneGraph/Port/Port.h"

#include <cassert>
#include <stdexcept>

Asset::Asset()
{
    CADacomb::Scene::Asset::setName("");
}

Asset::~Asset() {}

void Asset::setName(const std::string& newName)
{
    CADacomb::Scene::Asset::setName(newName);
    markModified();
}

size_t Asset::getRevision() const
{
    return revision;
}

bool Asset::getVisible() const
{
    return visible;
}

void Asset::setVisible(bool newVisible)
{
    visible = newVisible;
    markModified();
}

bool Asset::hasVisualRepresentation() const
{
    return true;
}

void Asset::markModified()
{
    revision++;
}

nlohmann::json Asset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = CADacomb::Scene::Asset::toJson(resourceStore);

    json["CadaverAsset"] = {
        { "Version",       1 },
        { "Visible", visible }
    };
    return json;
}

void Asset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    CADacomb::Scene::Asset::fromJson(json, resourceStore);

    const nlohmann::json& cadaverJson = json.at("CadaverAsset");
    assert(cadaverJson.at("Version").get<int>() == 1);

    visible = cadaverJson.at("Visible").get<bool>();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_test_macros.hpp>

class MockAsset : public Asset
{
  public:
    MockAsset() {}
    virtual ~MockAsset() {}

    std::string getType() const override
    {
        return "Triangulation";
    }
    std::string getDescription() const override
    {
        return "Mock";
    }
    size_t getSizeInBytes() const override
    {
        return sizeof(MockAsset);
    }
};

TEST_CASE("Asset/VisibilityGetterAndSetter")
{
    MockAsset asset;
    CHECK(asset.getVisible() == true);
    size_t initialRev = asset.getRevision();

    asset.setVisible(false);
    CHECK(asset.getVisible() == false);
    CHECK(asset.getRevision() == initialRev + 1);

    asset.setVisible(true);
    CHECK(asset.getVisible() == true);
    CHECK(asset.getRevision() == initialRev + 2);
}

TEST_CASE("Asset/InheritsCadacombSceneAsset")
{
    MockAsset asset;
    CHECK_FALSE(asset.getId().isEmpty());
    CHECK(asset.getName().empty());
    CHECK(asset.CADacomb::Scene::Asset::getName().empty());

    size_t initialRev = asset.getRevision();
    asset.setName("PartOne");
    CHECK(asset.getName() == "PartOne");
    CHECK(asset.CADacomb::Scene::Asset::getName() == "PartOne");
    CHECK(asset.getRevision() == initialRev + 1);

    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = asset.createPorts();
    REQUIRE(ports.size() == 2);
    CHECK(ports[0]->getName() == "Origin");
    CHECK(ports[1]->getName() == "Children");
}

TEST_CASE("Asset/JsonRoundTripVisibility")
{
    MockAsset original;
    original.setName("AnnotatedPart");
    original.setVisible(false);

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    MockAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "AnnotatedPart");
    CHECK(restored.getVisible() == false);
}
#endif
