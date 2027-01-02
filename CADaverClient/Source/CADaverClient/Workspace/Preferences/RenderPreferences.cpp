#include "CADaverClient/Workspace/Preferences/RenderPreferences.h"

RenderPreferences::RenderPreferences() {}

RenderPreferences::~RenderPreferences() {}

Polyglot::Node RenderPreferences::toNode() const
{
    Polyglot::Node node = {
        {             "meshColor",                                     Polyglot::Node(std::vector<Polyglot::Node>{ meshColor.r, meshColor.g, meshColor.b }) },
        {         "wireframeMode",                                                                                                            wireframeMode },
        {        "wireframeColor",                      Polyglot::Node(std::vector<Polyglot::Node>{ wireframeColor.r, wireframeColor.g, wireframeColor.b }) },
        {              "cullMode",                                                                                                                 cullMode },
        { "selectionOutlineColor", Polyglot::Node(std::vector<Polyglot::Node>{ selectionOutlineColor.r, selectionOutlineColor.g, selectionOutlineColor.b }) }
    };
    return node;
}

void RenderPreferences::fromNode(const Polyglot::Node& node)
{
    const auto& meshArr = node["meshColor"].asArray();
    meshColor.r         = meshArr[0].asFloat();
    meshColor.g         = meshArr[1].asFloat();
    meshColor.b         = meshArr[2].asFloat();

    wireframeMode = node["wireframeMode"].asInt();

    const auto& wireArr = node["wireframeColor"].asArray();
    wireframeColor.r    = wireArr[0].asFloat();
    wireframeColor.g    = wireArr[1].asFloat();
    wireframeColor.b    = wireArr[2].asFloat();

    cullMode = node["cullMode"].asInt();

    const auto& selOutlineArr = node["selectionOutlineColor"].asArray();
    selectionOutlineColor.r   = selOutlineArr[0].asFloat();
    selectionOutlineColor.g   = selOutlineArr[1].asFloat();
    selectionOutlineColor.b   = selOutlineArr[2].asFloat();
    notifyChanged();
}

nlohmann::json RenderPreferences::toJson() const
{
    nlohmann::json jsonObject;
    jsonObject["meshColor"]             = { meshColor.r, meshColor.g, meshColor.b };
    jsonObject["wireframeMode"]         = wireframeMode;
    jsonObject["wireframeColor"]        = { wireframeColor.r, wireframeColor.g, wireframeColor.b };
    jsonObject["cullMode"]              = cullMode;
    jsonObject["selectionOutlineColor"] = { selectionOutlineColor.r, selectionOutlineColor.g, selectionOutlineColor.b };
    return jsonObject;
}

void RenderPreferences::fromJson(const nlohmann::json& jsonObject)
{
    const auto& meshColorArray = jsonObject.at("meshColor");
    meshColor.r                = meshColorArray.at(0).get<float>();
    meshColor.g                = meshColorArray.at(1).get<float>();
    meshColor.b                = meshColorArray.at(2).get<float>();

    wireframeMode = jsonObject.at("wireframeMode").get<int>();

    const auto& wireColorArray = jsonObject.at("wireframeColor");
    wireframeColor.r           = wireColorArray.at(0).get<float>();
    wireframeColor.g           = wireColorArray.at(1).get<float>();
    wireframeColor.b           = wireColorArray.at(2).get<float>();

    cullMode = jsonObject.at("cullMode").get<int>();

    const auto& selOutlineArray = jsonObject.at("selectionOutlineColor");
    selectionOutlineColor.r     = selOutlineArray.at(0).get<float>();
    selectionOutlineColor.g     = selOutlineArray.at(1).get<float>();
    selectionOutlineColor.b     = selOutlineArray.at(2).get<float>();
    notifyChanged();
}

const glm::vec3& RenderPreferences::getMeshColor() const
{
    return meshColor;
}

void RenderPreferences::setMeshColor(const glm::vec3& color)
{
    meshColor = color;
    notifyChanged();
}

int RenderPreferences::getWireframeMode() const
{
    return wireframeMode;
}

void RenderPreferences::setWireframeMode(int mode)
{
    wireframeMode = mode;
    notifyChanged();
}

const glm::vec3& RenderPreferences::getWireframeColor() const
{
    return wireframeColor;
}

void RenderPreferences::setWireframeColor(const glm::vec3& color)
{
    wireframeColor = color;
    notifyChanged();
}

int RenderPreferences::getCullMode() const
{
    return cullMode;
}

void RenderPreferences::setCullMode(int mode)
{
    cullMode = mode;
    notifyChanged();
}

const glm::vec3& RenderPreferences::getSelectionOutlineColor() const
{
    return selectionOutlineColor;
}

void RenderPreferences::setSelectionOutlineColor(const glm::vec3& color)
{
    selectionOutlineColor = color;
    notifyChanged();
}

size_t RenderPreferences::getRevision() const
{
    return revision;
}

void RenderPreferences::setOnChanged(std::function<void()> callback)
{
    onChanged = std::move(callback);
}

void RenderPreferences::notifyChanged()
{
    revision++;
    if (onChanged)
    {
        onChanged();
    }
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("RenderPreferences/SelectionOutlineColorRoundTrip")
{
    RenderPreferences original;
    CHECK(original.getSelectionOutlineColor().r == Catch::Approx(0.62f));
    CHECK(original.getSelectionOutlineColor().g == Catch::Approx(0.65f));
    CHECK(original.getSelectionOutlineColor().b == Catch::Approx(0.70f));

    original.setSelectionOutlineColor(glm::vec3(0.4f, 0.45f, 0.5f));

    RenderPreferences fromJsonCopy;
    fromJsonCopy.fromJson(original.toJson());
    CHECK(fromJsonCopy.getSelectionOutlineColor().r == Catch::Approx(0.4f));
    CHECK(fromJsonCopy.getSelectionOutlineColor().g == Catch::Approx(0.45f));
    CHECK(fromJsonCopy.getSelectionOutlineColor().b == Catch::Approx(0.5f));

    RenderPreferences fromNodeCopy;
    fromNodeCopy.fromNode(original.toNode());
    CHECK(fromNodeCopy.getSelectionOutlineColor().r == Catch::Approx(0.4f));
    CHECK(fromNodeCopy.getSelectionOutlineColor().g == Catch::Approx(0.45f));
    CHECK(fromNodeCopy.getSelectionOutlineColor().b == Catch::Approx(0.5f));
}
#endif
