#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"

SceneGraphNodeItem::SceneGraphNodeItem() {}

SceneGraphNodeItem::~SceneGraphNodeItem() {}

const CADacomb::GUID& SceneGraphNodeItem::getNode() const
{
    return node;
}

void SceneGraphNodeItem::setNode(const CADacomb::GUID& node)
{
    this->node = node;
}

const std::string& SceneGraphNodeItem::getName() const
{
    return name;
}

void SceneGraphNodeItem::setName(const std::string& name)
{
    this->name = name;
}

const std::string& SceneGraphNodeItem::getAssetType() const
{
    return assetType;
}

void SceneGraphNodeItem::setAssetType(const std::string& assetType)
{
    this->assetType = assetType;
}

bool SceneGraphNodeItem::getIsRoot() const
{
    return isRoot;
}

void SceneGraphNodeItem::setIsRoot(bool isRoot)
{
    this->isRoot = isRoot;
}

bool SceneGraphNodeItem::getVisible() const
{
    return visible;
}

void SceneGraphNodeItem::setVisible(bool visible)
{
    this->visible = visible;
}

bool SceneGraphNodeItem::getHasVisualRepresentation() const
{
    return hasVisualRepresentation;
}

void SceneGraphNodeItem::setHasVisualRepresentation(bool hasVisualRepresentation)
{
    this->hasVisualRepresentation = hasVisualRepresentation;
}

bool SceneGraphNodeItem::getSelected() const
{
    return selected;
}

void SceneGraphNodeItem::setSelected(bool selected)
{
    this->selected = selected;
}

bool SceneGraphNodeItem::getIsFree() const
{
    return isFree;
}

void SceneGraphNodeItem::setIsFree(bool isFree)
{
    this->isFree = isFree;
}

const std::vector<SceneGraphPortItem>& SceneGraphNodeItem::getInputPorts() const
{
    return inputPorts;
}

std::vector<SceneGraphPortItem>& SceneGraphNodeItem::getInputPorts()
{
    return inputPorts;
}

const std::vector<SceneGraphPortItem>& SceneGraphNodeItem::getOutputPorts() const
{
    return outputPorts;
}

std::vector<SceneGraphPortItem>& SceneGraphNodeItem::getOutputPorts()
{
    return outputPorts;
}
