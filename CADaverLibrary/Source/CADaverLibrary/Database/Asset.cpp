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
#include "Database/Component/TextNoteComponent.h"

#include <catch2/catch_test_macros.hpp>

class MockAsset : public Asset
{
  public:
    MockAsset() {}
    virtual ~MockAsset() {}

    std::string getType() const override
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

TEST_CASE("Asset/ComponentLifecycle")
{
    MockAsset asset;
    CHECK(asset.getAttachments().empty());

    auto note = asset.addComponent<TextNoteComponent>();
    REQUIRE(note != nullptr);
    note->setText("Test Note");
    CHECK(asset.getAttachments().size() == 1);
    CHECK(asset.getComponent(note->getGuid()) == note);

    auto notes = asset.getAttachments<TextNoteComponent>();
    CHECK(notes.size() == 1);
    CHECK(notes[0]->getText() == "Test Note");

    bool removed = asset.removeComponent(note->getGuid());
    CHECK(removed == true);
    CHECK(asset.getAttachments().empty());
    CHECK(asset.getComponent(note->getGuid()) == nullptr);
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

    auto note = original.addComponent<TextNoteComponent>();
    REQUIRE(note != nullptr);
    note->setName("DesignNote");
    note->setText("Check fillet radius");

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);

    MockAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "AnnotatedPart");
    CHECK(restored.getVisible() == false);

    auto restoredNotes = restored.getAttachments<TextNoteComponent>();
    REQUIRE(restoredNotes.size() == 1);
    CHECK(restoredNotes[0]->getGuid() == note->getGuid());
    CHECK(restoredNotes[0]->getName() == "DesignNote");
    CHECK(restoredNotes[0]->getText() == "Check fillet radius");
}
#endif
