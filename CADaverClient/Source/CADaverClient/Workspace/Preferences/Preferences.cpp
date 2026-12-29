#include "CADaverClient/Workspace/Preferences/Preferences.h"

#include <functional>
#include <map>

Preferences::Preferences() {}

Preferences::~Preferences() {}

Polyglot::Node Preferences::toNode() const
{
    return Polyglot::Node({
      {     "ui",     uiPreferences.toNode() },
      { "camera", cameraPreferences.toNode() },
      { "render", renderPreferences.toNode() },
      {    "svo",    svoPreferences.toNode() },
      {    "sdf",    sdfPreferences.toNode() }
    });
}

void Preferences::fromNode(const Polyglot::Node& node)
{
    if (node.contains("ui"))
    {
        uiPreferences.fromNode(node["ui"]);
    }
    if (node.contains("camera"))
    {
        cameraPreferences.fromNode(node["camera"]);
    }
    if (node.contains("render"))
    {
        renderPreferences.fromNode(node["render"]);
    }
    if (node.contains("svo"))
    {
        svoPreferences.fromNode(node["svo"]);
    }
    if (node.contains("sdf"))
    {
        sdfPreferences.fromNode(node["sdf"]);
    }
}

nlohmann::json Preferences::toJson() const
{
    nlohmann::json jsonObject;
    jsonObject["ui"]     = uiPreferences.toJson();
    jsonObject["camera"] = cameraPreferences.toJson();
    jsonObject["render"] = renderPreferences.toJson();
    jsonObject["svo"]    = svoPreferences.toJson();
    jsonObject["sdf"]    = sdfPreferences.toJson();
    return jsonObject;
}

void Preferences::fromJson(const nlohmann::json& jsonObject)
{
    uiPreferences.fromJson(jsonObject.at("ui"));
    cameraPreferences.fromJson(jsonObject.at("camera"));
    renderPreferences.fromJson(jsonObject.at("render"));
    svoPreferences.fromJson(jsonObject.at("svo"));
    sdfPreferences.fromJson(jsonObject.at("sdf"));
}

UIPreferences& Preferences::getUIPreferences()
{
    return uiPreferences;
}

const UIPreferences& Preferences::getUIPreferences() const
{
    return uiPreferences;
}

CameraPreferences& Preferences::getCameraPreferences()
{
    return cameraPreferences;
}

const CameraPreferences& Preferences::getCameraPreferences() const
{
    return cameraPreferences;
}

RenderPreferences& Preferences::getRenderPreferences()
{
    return renderPreferences;
}

const RenderPreferences& Preferences::getRenderPreferences() const
{
    return renderPreferences;
}

SVOPreferences& Preferences::getSVOPreferences()
{
    return svoPreferences;
}

const SVOPreferences& Preferences::getSVOPreferences() const
{
    return svoPreferences;
}

SdfPreferences& Preferences::getSdfPreferences()
{
    return sdfPreferences;
}

const SdfPreferences& Preferences::getSdfPreferences() const
{
    return sdfPreferences;
}

size_t Preferences::getRevision() const
{
    return uiPreferences.getRevision() + cameraPreferences.getRevision() + renderPreferences.getRevision() + svoPreferences.getRevision() + sdfPreferences.getRevision();
}

Polyglot::Node Preferences::toAPI() const
{
    std::map<std::string, Polyglot::Node> api;
    api["getUI"]       = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return uiPreferences.toNode(); });
    api["getCamera"]   = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return cameraPreferences.toNode(); });
    api["getRender"]   = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return renderPreferences.toNode(); });
    api["getSVO"]      = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return svoPreferences.toNode(); });
    api["getSdf"]      = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return sdfPreferences.toNode(); });
    api["getRevision"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(getRevision())); });
    api["inspect"]     = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return toNode(); });
    return Polyglot::Node(api);
}
