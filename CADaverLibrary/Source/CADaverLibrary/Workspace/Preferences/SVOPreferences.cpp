#include "Workspace/Preferences/SVOPreferences.h"

SVOPreferences::SVOPreferences() {}

SVOPreferences::~SVOPreferences() {}

Polyglot::Node SVOPreferences::toNode() const
{
    Polyglot::Node node = {
        {       "renderMode",                       renderMode },
        {     "minPixelSize",                     minPixelSize },
        {         "maxDepth",                         maxDepth },
        { "rebuildRequested",                 rebuildRequested },
        {   "rebuildCounter", static_cast<int>(rebuildCounter) }
    };
    return node;
}

void SVOPreferences::fromNode(const Polyglot::Node& node)
{
    renderMode       = node["renderMode"].asInt();
    minPixelSize     = node["minPixelSize"].asDouble();
    maxDepth         = node["maxDepth"].asInt();
    rebuildRequested = node["rebuildRequested"].asBool();
    rebuildCounter   = static_cast<size_t>(node["rebuildCounter"].asInt());
    dirty            = true;
}

nlohmann::json SVOPreferences::toJson() const
{
    nlohmann::json jsonObject;
    jsonObject["renderMode"]       = renderMode;
    jsonObject["minPixelSize"]     = minPixelSize;
    jsonObject["maxDepth"]         = maxDepth;
    jsonObject["rebuildRequested"] = rebuildRequested;
    jsonObject["rebuildCounter"]   = rebuildCounter;
    return jsonObject;
}

void SVOPreferences::fromJson(const nlohmann::json& jsonObject)
{
    renderMode       = jsonObject.at("renderMode").get<int>();
    minPixelSize     = jsonObject.at("minPixelSize").get<double>();
    maxDepth         = jsonObject.at("maxDepth").get<int>();
    rebuildRequested = jsonObject.at("rebuildRequested").get<bool>();
    rebuildCounter   = jsonObject.at("rebuildCounter").get<size_t>();
    dirty            = true;
}

int SVOPreferences::getRenderMode() const
{
    return renderMode;
}

void SVOPreferences::setRenderMode(int mode)
{
    renderMode = mode;
    dirty      = true;
}

double SVOPreferences::getMinPixelSize() const
{
    return minPixelSize;
}

void SVOPreferences::setMinPixelSize(double size)
{
    minPixelSize = size;
    dirty        = true;
}

int SVOPreferences::getMaxDepth() const
{
    return maxDepth;
}

void SVOPreferences::setMaxDepth(int depth)
{
    maxDepth = depth;
    dirty    = true;
}

bool SVOPreferences::isRebuildRequested() const
{
    return rebuildRequested;
}

void SVOPreferences::requestRebuild()
{
    rebuildRequested = true;
    rebuildCounter++;
    dirty = true;
}

void SVOPreferences::clearRebuildRequested()
{
    rebuildRequested = false;
}

size_t SVOPreferences::getRebuildCounter() const
{
    return rebuildCounter;
}

bool SVOPreferences::isDirty() const
{
    return dirty;
}

void SVOPreferences::markClean()
{
    dirty = false;
}

void SVOPreferences::markDirty()
{
    dirty = true;
}
