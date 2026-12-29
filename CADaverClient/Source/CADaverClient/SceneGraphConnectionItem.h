#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"

#include <cstddef>

// View-model data describing a PortConnection resolved to GraphEditor node and slot indices.
class SceneGraphConnectionItem final
{
  public:
    SceneGraphConnectionItem();
    virtual ~SceneGraphConnectionItem();

    const CADacomb::GUID&                getConnection() const;
    void                                 setConnection(const CADacomb::GUID& connection);
    CADacomb::SceneGraph::ConnectionMode getMode() const;
    void                                 setMode(CADacomb::SceneGraph::ConnectionMode mode);
    const CADacomb::GUID&                getParent() const;
    void                                 setParent(const CADacomb::GUID& parent);
    const CADacomb::GUID&                getParentPort() const;
    void                                 setParentPort(const CADacomb::GUID& parentPort);
    const CADacomb::GUID&                getChild() const;
    void                                 setChild(const CADacomb::GUID& child);
    const CADacomb::GUID&                getChildPort() const;
    void                                 setChildPort(const CADacomb::GUID& childPort);
    size_t                               getParentNodeIndex() const;
    void                                 setParentNodeIndex(size_t parentNodeIndex);
    size_t                               getParentOutputSlotIndex() const;
    void                                 setParentOutputSlotIndex(size_t parentOutputSlotIndex);
    size_t                               getChildNodeIndex() const;
    void                                 setChildNodeIndex(size_t childNodeIndex);
    size_t                               getChildInputSlotIndex() const;
    void                                 setChildInputSlotIndex(size_t childInputSlotIndex);

  private:
    CADacomb::GUID                       connection;
    CADacomb::SceneGraph::ConnectionMode mode = CADacomb::SceneGraph::ConnectionMode::Attach;
    CADacomb::GUID                       parent;
    CADacomb::GUID                       parentPort;
    CADacomb::GUID                       child;
    CADacomb::GUID                       childPort;
    size_t                               parentNodeIndex       = 0;
    size_t                               parentOutputSlotIndex = 0;
    size_t                               childNodeIndex        = 0;
    size_t                               childInputSlotIndex   = 0;
};
