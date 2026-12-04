#include "Database/Asset.h"

#include "Database/Component/ComponentFactory.h"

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

void Asset::markModified()
{
    revision++;
}

CADacomb::GUID Asset::addComponent(std::shared_ptr<AssetComponent> component)
{
    if (!component || !component->isCompatible(getType()))
    {
        return CADacomb::GUID();
    }

    CADacomb::GUID componentGuid = component->getGuid();
    components[componentGuid]    = std::move(component);
    markModified();
    return componentGuid;
}

bool Asset::removeComponent(const CADacomb::GUID& componentGuid)
{
    auto it = components.find(componentGuid);
    if (it != components.end())
    {
        components.erase(it);
        markModified();
        return true;
    }
    return false;
}

std::shared_ptr<AssetComponent> Asset::getComponent(const CADacomb::GUID& componentGuid) const
{
    auto it = components.find(componentGuid);
    if (it != components.end())
    {
        return it->second;
    }
    return nullptr;
}

std::vector<std::shared_ptr<AssetComponent>> Asset::getAttachments() const
{
    std::vector<std::shared_ptr<AssetComponent>> list;
    list.reserve(components.size());
    for (const auto& pair : components)
    {
        list.push_back(pair.second);
    }
    return list;
}

nlohmann::json Asset::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json json = CADacomb::Scene::Asset::toJson(resourceStore);

    nlohmann::json componentsJson = nlohmann::json::array();
    for (const auto& pair : components)
    {
        componentsJson.push_back(pair.second->toJson());
    }

    json["CadaverAsset"] = {
        {    "Version",              1 },
        {    "Visible",        visible },
        { "Components", componentsJson }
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

    components.clear();
    ComponentFactory factory;
    for (const nlohmann::json& compJson : cadaverJson.at("Components"))
    {
        std::string                     compType  = compJson.at("type").get<std::string>();
        std::shared_ptr<AssetComponent> component = factory.create(compType);
        if (!component || !component->isCompatible(getType()))
        {
            throw std::runtime_error("Invalid or incompatible AssetComponent type: " + compType);
        }
        component->fromJson(compJson);
        components[component->getGuid()] = std::move(component);
    }

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"
#include "Database/Component/FaceValuesComponent.h"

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

class MockAssetComponent : public AssetComponent
{
  public:
    MockAssetComponent() {}
    virtual ~MockAssetComponent() {}

    std::string getType() const override
    {
        return "Mock";
    }
    std::string getDescription() const override
    {
        return "";
    }
    size_t getSizeInBytes() const override
    {
        return sizeof(MockAssetComponent);
    }
    bool isCompatible(const std::string&) const override
    {
        return true;
    }
    nlohmann::json toDataJson() const override
    {
        return {
            { "Version", 1 }
        };
    }
    void fromDataJson(const nlohmann::json& jsonObject) override
    {
        jsonObject.at("Version").get<int>();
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

TEST_CASE("Asset/ComponentLifecycle")
{
    MockAsset asset;
    CHECK(asset.getAttachments().empty());

    auto comp = asset.addComponent<MockAssetComponent>();
    REQUIRE(comp != nullptr);
    comp->setName("MockComp");
    CHECK(asset.getAttachments().size() == 1);
    CHECK(asset.getComponent(comp->getGuid()) == comp);

    auto comps = asset.getAttachments<MockAssetComponent>();
    CHECK(comps.size() == 1);
    CHECK(comps[0]->getName() == "MockComp");

    bool removed = asset.removeComponent(comp->getGuid());
    CHECK(removed == true);
    CHECK(asset.getAttachments().empty());
    CHECK(asset.getComponent(comp->getGuid()) == nullptr);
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

TEST_CASE("Asset/JsonRoundTripVisibilityAndComponents")
{
    MockAsset original;
    original.setName("AnnotatedPart");
    original.setVisible(false);

    auto faces = original.addComponent<FaceValuesComponent>();
    REQUIRE(faces != nullptr);
    faces->setName("Clusters");
    faces->setValues({ { { "cluster", 3 } } });

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);

    MockAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "AnnotatedPart");
    CHECK(restored.getVisible() == false);

    auto restoredFaces = restored.getAttachments<FaceValuesComponent>();
    REQUIRE(restoredFaces.size() == 1);
    CHECK(restoredFaces[0]->getGuid() == faces->getGuid());
    CHECK(restoredFaces[0]->getName() == "Clusters");
    CHECK(restoredFaces[0]->getValues()[0].at("cluster").get<int>() == 3);
}
#endif
