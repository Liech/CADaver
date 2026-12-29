#include "Resources/TextNote/TextNoteAsset.h"
#include <cassert>
#include <functional>
#include <map>

#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Resources/TextNote/TextSourcePort.h"
#include <cassert>

#include <cassert>
#include <stdexcept>

TextNoteAsset::TextNoteAsset()
{
    std::unique_ptr<CADacomb::SceneGraph::OriginPort> origin = std::make_unique<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(std::move(origin));
    addPort(std::make_unique<TextSourcePort>());
}

TextNoteAsset::TextNoteAsset(const std::string& textInput)
  : text(textInput)
{
    std::unique_ptr<CADacomb::SceneGraph::OriginPort> origin = std::make_unique<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(std::move(origin));
    addPort(std::make_unique<TextSourcePort>());
}

TextNoteAsset::~TextNoteAsset() {}

std::string TextNoteAsset::getType() const
{
    return "TextNote";
}

std::string TextNoteAsset::getDescription() const
{
    return "Asset: TextNote\nPurpose: Text note. Text note with Base attachment ports (Origin/Children) and a Text link port. Can be attached to other assets.";
}

size_t TextNoteAsset::getSizeInBytes() const
{
    return sizeof(TextNoteAsset) + text.capacity();
}

const std::string& TextNoteAsset::getText() const
{
    return text;
}

void TextNoteAsset::setText(const std::string& newText)
{
    text = newText;
    markModified();
}

nlohmann::json TextNoteAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        { "Version",    1 },
        {    "Text", text }
    };
    return json;
}

void TextNoteAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    text = assetData.at("Text").get<std::string>();
    markModified();
}

Polyglot::Node TextNoteAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getText"]                            = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(text); });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("TextNoteAsset/PortsAndJsonRoundTrip")
{
    TextNoteAsset original("Check fillet radius");
    original.setName("DesignNote");
    CHECK(original.getType() == "TextNote");

    const std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>>& ports = original.getPorts();
    REQUIRE(ports.size() == 2);
    CHECK(ports[0]->getName() == "Origin");
    CHECK(ports[0]->getGender() == CADacomb::SceneGraph::PortGender::Male);
    CHECK(ports[1]->getClassName() == "TextSourcePort");
    CHECK(ports[1]->getType() == "Text");
    CHECK(ports[1]->getGender() == CADacomb::SceneGraph::PortGender::Male);

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    TextNoteAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "DesignNote");
    CHECK(restored.getText() == "Check fillet radius");
}
#endif
