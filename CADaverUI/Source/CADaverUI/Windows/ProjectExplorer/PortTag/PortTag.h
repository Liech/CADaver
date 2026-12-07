#pragma once

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Util/GUID.h"

#include <cstddef>
#include <functional>
#include <glm/glm.hpp>
#include <imgui.h>
#include <string>
#include <vector>

class GatedDatabase;
class SceneGraphNodeItem;
class SceneGraphPortItem;
class SceneGraphViewModel;
class SvgIconRenderer;
class Windows;

// Base UI representation of a SceneGraph port handling visibility, rendering, tooltips, drop binding, and context menus.
class PortTag
{
  public:
    PortTag();
    virtual ~PortTag();

    bool  isFull(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const;
    float computeWidth(const SceneGraphPortItem& port, size_t connectionCount) const;
    void  render(const SceneGraphViewModel&                                                   model,
                 const std::string&                                                           pillId,
                 size_t                                                                       connectionCount,
                 bool                                                                         isOutput,
                 SvgIconRenderer&                                                             iconRenderer,
                 const SceneGraphNodeItem&                                                    node,
                 const SceneGraphPortItem&                                                    port,
                 const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDrop,
                 const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClick) const;

    virtual bool shouldDisplay(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const;
    virtual bool canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const SceneGraphPortItem& targetPort, const CADacomb::GUID& draggedNodeId, bool isOutput) const;
    virtual bool isAttachPort() const;
    virtual CADacomb::SceneGraph::ConnectionMode getConnectionMode() const;
    virtual std::string                          getModeLabel() const;
    virtual size_t                               getConnectionLimit(const SceneGraphPortItem& port, bool isOutput) const;
    virtual std::string                          getIconName() const;
    virtual std::string                          getDescription(const SceneGraphPortItem& port) const;
    virtual bool                                 hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const;
    virtual void                                 renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const;
    virtual void                                 computeAttachBinding(GatedDatabase&            gatedDatabase,
                                                                      const CADacomb::GUID&     parentNodeId,
                                                                      const CADacomb::GUID&     childNodeId,
                                                                      const SceneGraphPortItem& parentPort,
                                                                      std::vector<double>&      outParentParameters,
                                                                      glm::dmat4&               outLocalOffset) const;

  protected:
    virtual void renderTooltip(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const;
    virtual void renderTooltipDetails(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const;
    ImU32        computeContrastingTextColor(ImU32 backgroundColor) const;
};
