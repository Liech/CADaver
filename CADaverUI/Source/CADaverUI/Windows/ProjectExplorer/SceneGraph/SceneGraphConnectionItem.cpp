#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"

SceneGraphConnectionItem::SceneGraphConnectionItem() {}

SceneGraphConnectionItem::~SceneGraphConnectionItem() {}

const CADacomb::GUID& SceneGraphConnectionItem::getConnection() const
{
    return connection;
}

void SceneGraphConnectionItem::setConnection(const CADacomb::GUID& connection)
{
    this->connection = connection;
}

CADacomb::SceneGraph::ConnectionMode SceneGraphConnectionItem::getMode() const
{
    return mode;
}

void SceneGraphConnectionItem::setMode(CADacomb::SceneGraph::ConnectionMode mode)
{
    this->mode = mode;
}

const CADacomb::GUID& SceneGraphConnectionItem::getParent() const
{
    return parent;
}

void SceneGraphConnectionItem::setParent(const CADacomb::GUID& parent)
{
    this->parent = parent;
}

const CADacomb::GUID& SceneGraphConnectionItem::getParentPort() const
{
    return parentPort;
}

void SceneGraphConnectionItem::setParentPort(const CADacomb::GUID& parentPort)
{
    this->parentPort = parentPort;
}

const CADacomb::GUID& SceneGraphConnectionItem::getChild() const
{
    return child;
}

void SceneGraphConnectionItem::setChild(const CADacomb::GUID& child)
{
    this->child = child;
}

const CADacomb::GUID& SceneGraphConnectionItem::getChildPort() const
{
    return childPort;
}

void SceneGraphConnectionItem::setChildPort(const CADacomb::GUID& childPort)
{
    this->childPort = childPort;
}

size_t SceneGraphConnectionItem::getParentNodeIndex() const
{
    return parentNodeIndex;
}

void SceneGraphConnectionItem::setParentNodeIndex(size_t parentNodeIndex)
{
    this->parentNodeIndex = parentNodeIndex;
}

size_t SceneGraphConnectionItem::getParentOutputSlotIndex() const
{
    return parentOutputSlotIndex;
}

void SceneGraphConnectionItem::setParentOutputSlotIndex(size_t parentOutputSlotIndex)
{
    this->parentOutputSlotIndex = parentOutputSlotIndex;
}

size_t SceneGraphConnectionItem::getChildNodeIndex() const
{
    return childNodeIndex;
}

void SceneGraphConnectionItem::setChildNodeIndex(size_t childNodeIndex)
{
    this->childNodeIndex = childNodeIndex;
}

size_t SceneGraphConnectionItem::getChildInputSlotIndex() const
{
    return childInputSlotIndex;
}

void SceneGraphConnectionItem::setChildInputSlotIndex(size_t childInputSlotIndex)
{
    this->childInputSlotIndex = childInputSlotIndex;
}
