#include "CADaverClient/Snapshot/ConnectionSnapshot.h"

#include "CADacomb/Scene/SceneGraph/PortConnection.h"

ConnectionSnapshot::ConnectionSnapshot() {}

ConnectionSnapshot::~ConnectionSnapshot() {}

ConnectionSnapshot ConnectionSnapshot::fromConnection(const CADacomb::SceneGraph::PortConnection& connection)
{
    ConnectionSnapshot snapshot;
    snapshot.id           = connection.getId();
    snapshot.mode         = connection.getMode();
    snapshot.parentNodeId = connection.getParentNodeId();
    snapshot.parentPortId = connection.getParentPortId();
    snapshot.childNodeId  = connection.getChildNodeId();
    snapshot.childPortId  = connection.getChildPortId();
    return snapshot;
}

ConnectionSnapshot ConnectionSnapshot::fromNode(const Polyglot::Node& node)
{
    ConnectionSnapshot snapshot;
    snapshot.id           = CADacomb::GUID(node["id"].asString());
    snapshot.mode         = CADacomb::SceneGraph::connectionModeFromString(node["mode"].asString());
    snapshot.parentNodeId = CADacomb::GUID(node["parentNodeId"].asString());
    snapshot.parentPortId = CADacomb::GUID(node["parentPortId"].asString());
    snapshot.childNodeId  = CADacomb::GUID(node["childNodeId"].asString());
    snapshot.childPortId  = CADacomb::GUID(node["childPortId"].asString());
    return snapshot;
}

Polyglot::Node ConnectionSnapshot::toNode() const
{
    return Polyglot::Node({
      {           "id",                        id.toString() },
      {         "mode", CADacomb::SceneGraph::toString(mode) },
      { "parentNodeId",              parentNodeId.toString() },
      { "parentPortId",              parentPortId.toString() },
      {  "childNodeId",               childNodeId.toString() },
      {  "childPortId",               childPortId.toString() }
    });
}

const CADacomb::GUID& ConnectionSnapshot::getId() const
{
    return id;
}

void ConnectionSnapshot::setId(const CADacomb::GUID& newId)
{
    id = newId;
}

CADacomb::SceneGraph::ConnectionMode ConnectionSnapshot::getMode() const
{
    return mode;
}

void ConnectionSnapshot::setMode(CADacomb::SceneGraph::ConnectionMode newMode)
{
    mode = newMode;
}

const CADacomb::GUID& ConnectionSnapshot::getParentNodeId() const
{
    return parentNodeId;
}

void ConnectionSnapshot::setParentNodeId(const CADacomb::GUID& nodeId)
{
    parentNodeId = nodeId;
}

const CADacomb::GUID& ConnectionSnapshot::getParentPortId() const
{
    return parentPortId;
}

void ConnectionSnapshot::setParentPortId(const CADacomb::GUID& portId)
{
    parentPortId = portId;
}

const CADacomb::GUID& ConnectionSnapshot::getChildNodeId() const
{
    return childNodeId;
}

void ConnectionSnapshot::setChildNodeId(const CADacomb::GUID& nodeId)
{
    childNodeId = nodeId;
}

const CADacomb::GUID& ConnectionSnapshot::getChildPortId() const
{
    return childPortId;
}

void ConnectionSnapshot::setChildPortId(const CADacomb::GUID& portId)
{
    childPortId = portId;
}
