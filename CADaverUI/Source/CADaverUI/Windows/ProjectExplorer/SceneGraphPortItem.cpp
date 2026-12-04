#include "Windows/ProjectExplorer/SceneGraphPortItem.h"

SceneGraphPortItem::SceneGraphPortItem() {}

SceneGraphPortItem::~SceneGraphPortItem() {}

const CADacomb::GUID& SceneGraphPortItem::getPort() const
{
    return port;
}

void SceneGraphPortItem::setPort(const CADacomb::GUID& port)
{
    this->port = port;
}

const std::string& SceneGraphPortItem::getName() const
{
    return name;
}

void SceneGraphPortItem::setName(const std::string& name)
{
    this->name = name;
}

const std::string& SceneGraphPortItem::getClassName() const
{
    return className;
}

void SceneGraphPortItem::setClassName(const std::string& className)
{
    this->className = className;
}

const std::string& SceneGraphPortItem::getType() const
{
    return type;
}

void SceneGraphPortItem::setType(const std::string& type)
{
    this->type = type;
}

CADacomb::SceneGraph::PortGender SceneGraphPortItem::getGender() const
{
    return gender;
}

void SceneGraphPortItem::setGender(CADacomb::SceneGraph::PortGender gender)
{
    this->gender = gender;
}

ImU32 SceneGraphPortItem::getColor() const
{
    return color;
}

void SceneGraphPortItem::setColor(ImU32 color)
{
    this->color = color;
}

const std::vector<double>& SceneGraphPortItem::getDefaultParameters() const
{
    return defaultParameters;
}

void SceneGraphPortItem::setDefaultParameters(const std::vector<double>& defaultParameters)
{
    this->defaultParameters = defaultParameters;
}
