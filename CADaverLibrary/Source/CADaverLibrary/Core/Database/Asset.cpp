#include "Core/Database/Asset.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/Port/Roadblock.h"
#include "Core/Database/CadaverPorts.h"
#include "Core/Utility/MatrixJson.h"

#include <cassert>
#include <functional>
#include <map>
#include <stdexcept>
#include <vector>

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
    CadaverPorts::registerPorts();
    CADacomb::Scene::Asset::fromJson(json, resourceStore);

    const nlohmann::json& cadaverJson = json.at("CadaverAsset");
    assert(cadaverJson.at("Version").get<int>() == 1);

    visible = cadaverJson.at("Visible").get<bool>();
    markModified();
}

Polyglot::Node Asset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api;
    api["getId"]          = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(getId().toString()); });
    api["getName"]        = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(getName()); });
    api["getType"]        = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(getType()); });
    api["getDescription"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(getDescription()); });
    api["getVisible"]     = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(getVisible()); });
    api["getRevision"]    = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(getRevision())); });
    api["getSizeInBytes"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(getSizeInBytes())); });
    api["hasVisualRepresentation"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(hasVisualRepresentation()); });
    api["getWorldTransform"] =
      std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(MatrixJson::toJson(getWorldTransform())); });
    api["getPorts"] = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          std::vector<Polyglot::Node> portApis;
          for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : getPorts())
          {
              if (port)
              {
                  std::map<std::string, Polyglot::Node> portApi;
                  portApi["getId"]        = std::function<Polyglot::Node(const Polyglot::Node&)>([port](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(port->getId().toString()); });
                  portApi["getName"]      = std::function<Polyglot::Node(const Polyglot::Node&)>([port](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(port->getName()); });
                  portApi["getType"]      = std::function<Polyglot::Node(const Polyglot::Node&)>([port](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(port->getType()); });
                  portApi["getClassName"] = std::function<Polyglot::Node(const Polyglot::Node&)>([port](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(port->getClassName()); });
                  portApi["getGender"]    = std::function<Polyglot::Node(const Polyglot::Node&)>(
                    [port](const Polyglot::Node&) -> Polyglot::Node
                    {
                        const CADacomb::SceneGraph::PortGender gender = port->getGender();
                        return Polyglot::Node(gender == CADacomb::SceneGraph::PortGender::Male ? "Male" : (gender == CADacomb::SceneGraph::PortGender::Female ? "Female" : "Neutral"));
                    });
                  portApi["getDimensionCount"] =
                    std::function<Polyglot::Node(const Polyglot::Node&)>([port](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(port->getDimensionCount())); });
                  portApi["getMaxAttachments"] =
                    std::function<Polyglot::Node(const Polyglot::Node&)>([port](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(port->getMaxAttachments())); });
                  portApi["getMaxLinks"] =
                    std::function<Polyglot::Node(const Polyglot::Node&)>([port](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(port->getMaxLinks())); });
                  portApi["isRoadblock"] = std::function<Polyglot::Node(const Polyglot::Node&)>(
                    [port](const Polyglot::Node&) -> Polyglot::Node
                    {
                        const auto* roadblock = dynamic_cast<const CADacomb::SceneGraph::Roadblock*>(port.get());
                        return Polyglot::Node(roadblock != nullptr && roadblock->isRoadblock());
                    });
                  portApi["inspect"] = std::function<Polyglot::Node(const Polyglot::Node&)>([port](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(port->toJson()); });
                  portApis.push_back(Polyglot::Node(portApi));
              }
          }
          return Polyglot::Node(portApis);
      });
    return Polyglot::Node(api);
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

    CHECK(asset.getPorts().empty());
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

TEST_CASE("Asset/ToAPI")
{
    MockAsset asset;
    asset.setName("ApiPart");
    asset.setVisible(false);

    Polyglot::Node api = asset.toAPI();
    CHECK(api["getId"].asFunction()(Polyglot::Node()).asString() == asset.getId().toString());
    CHECK(api["getName"].asFunction()(Polyglot::Node()).asString() == "ApiPart");
    CHECK(api["getType"].asFunction()(Polyglot::Node()).asString() == "Triangulation");
    CHECK(api["getVisible"].asFunction()(Polyglot::Node()).asBool() == false);
    CHECK(api["getRevision"].asFunction()(Polyglot::Node()).asInt64() == static_cast<int64_t>(asset.getRevision()));
    CHECK(api["hasVisualRepresentation"].asFunction()(Polyglot::Node()).asBool() == true);

    asset.setName("UpdatedPart");
    asset.setVisible(true);
    CHECK(api["getName"].asFunction()(Polyglot::Node()).asString() == "UpdatedPart");
    CHECK(api["getVisible"].asFunction()(Polyglot::Node()).asBool() == true);
    CHECK(api.toJson().is_object());
}
#endif
