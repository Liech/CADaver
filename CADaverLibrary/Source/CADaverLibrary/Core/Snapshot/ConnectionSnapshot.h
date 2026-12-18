#pragma once

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Core/Util/GUID.h"
#include "Polyglot/Node.h"

namespace CADacomb::SceneGraph
{
    class PortConnection;
}

// Asset-agnostic snapshot of a single SceneGraph PortConnection.
class ConnectionSnapshot
{
  public:
    ConnectionSnapshot();
    virtual ~ConnectionSnapshot();

    static ConnectionSnapshot fromConnection(const CADacomb::SceneGraph::PortConnection& connection);
    static ConnectionSnapshot fromNode(const Polyglot::Node& node);
    Polyglot::Node            toNode() const;

    const CADacomb::GUID&                getId() const;
    void                                 setId(const CADacomb::GUID& newId);
    CADacomb::SceneGraph::ConnectionMode getMode() const;
    void                                 setMode(CADacomb::SceneGraph::ConnectionMode newMode);
    const CADacomb::GUID&                getParentNodeId() const;
    void                                 setParentNodeId(const CADacomb::GUID& nodeId);
    const CADacomb::GUID&                getParentPortId() const;
    void                                 setParentPortId(const CADacomb::GUID& portId);
    const CADacomb::GUID&                getChildNodeId() const;
    void                                 setChildNodeId(const CADacomb::GUID& nodeId);
    const CADacomb::GUID&                getChildPortId() const;
    void                                 setChildPortId(const CADacomb::GUID& portId);

  private:
    CADacomb::GUID                       id;
    CADacomb::SceneGraph::ConnectionMode mode = CADacomb::SceneGraph::ConnectionMode::Attach;
    CADacomb::GUID                       parentNodeId;
    CADacomb::GUID                       parentPortId;
    CADacomb::GUID                       childNodeId;
    CADacomb::GUID                       childPortId;
};
