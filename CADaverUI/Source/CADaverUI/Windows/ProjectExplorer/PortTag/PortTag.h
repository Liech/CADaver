#pragma once

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Util/GUID.h"

#include <cstddef>
#include <glm/glm.hpp>
#include <string>
#include <vector>

class GatedDatabase;
class SceneGraphNodeItem;
class SceneGraphViewModel;
class Windows;

// Pure interface defining UI presentation, visibility, drop binding, tooltips, and context menu behavior of a SceneGraph port.
class PortTag
{
  public:
    PortTag();
    virtual ~PortTag();

    virtual bool canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const CADacomb::GUID& draggedNodeId, bool isOutput) const = 0;
    virtual bool isAttachPort() const                                                                                                                            = 0;

    virtual CADacomb::SceneGraph::ConnectionMode getConnectionMode() const  = 0;
    virtual std::string                          getModeLabel() const       = 0;
    virtual size_t                               getConnectionLimit() const = 0;
    virtual std::string                          getIconName() const        = 0;
    virtual std::string                          getDescription() const     = 0;

    virtual void render() const                                                                                          = 0;
    virtual bool hasContextMenu(const SceneGraphNodeItem& node) const                                                    = 0;
    virtual void renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const = 0;

    virtual void computeAttachBinding(GatedDatabase&        gatedDatabase,
                                      const CADacomb::GUID& parentNodeId,
                                      const CADacomb::GUID& childNodeId,
                                      std::vector<double>&  outParentParameters,
                                      glm::dmat4&           outLocalOffset) const = 0;
};
