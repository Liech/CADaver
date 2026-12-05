#include "Database/Asset.h"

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

nlohmann::json Asset::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json json = CADacomb::Scene::Asset::toJson(resourceStore);

    json["CadaverAsset"] = {
        { "Version",       1 },
        { "Visible", visible }
    };
    return json;
}

void Asset::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
{
    CADacomb::Scene::Asset::fromJson(json, resourceStore);

    const nlohmann::json& cadaverJson = json.at("CadaverAsset");
    int                   version     = cadaverJson.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported CadaverAsset version");
    }

    visible = cadaverJson.at("Visible").get<bool>();
    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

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

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);

    MockAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "AnnotatedPart");
    CHECK(restored.getVisible() == false);
}
#endif
