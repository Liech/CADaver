#pragma once

#include "CADacomb/Util/GUID.h"
#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"

#include <cstddef>
#include <functional>
#include <imgui.h>
#include <string>

class PortTag;
class SceneGraphNodeItem;
class SceneGraphPortItem;
class SceneGraphViewModel;
class SvgIconRenderer;

// Lays out and renders visible ports of a SceneGraphNodeItem using the PortTag interface and PortTagFactory.
class PortTagRenderer
{
  public:
    PortTagRenderer();
    virtual ~PortTagRenderer();

    void render(const SceneGraphViewModel&                                                   model,
                const SceneGraphNodeItem&                                                    node,
                float                                                                        startX,
                float                                                                        maxWidth,
                SvgIconRenderer&                                                             iconRenderer,
                const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnOutputPort,
                const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnInputPort,
                const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClickOutputPort) const;

    const PortTagFactory& getTagFactory() const;
    PortTagFactory&       getTagFactory();

  private:
    size_t countOutputConnections(const SceneGraphViewModel& model, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const;
    size_t countInputConnections(const SceneGraphViewModel& model, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const;
    bool   canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const SceneGraphPortItem& targetPort, const CADacomb::GUID& draggedNodeId, bool isOutput) const;

    float computePillWidth(const SceneGraphPortItem& port, size_t connectionCount) const;
    ImU32 computeContrastingTextColor(ImU32 backgroundColor) const;

    void renderPill(const SceneGraphViewModel&                                                   model,
                    const PortTag&                                                               tag,
                    const std::string&                                                           pillId,
                    size_t                                                                       connectionCount,
                    bool                                                                         isOutput,
                    SvgIconRenderer&                                                             iconRenderer,
                    const SceneGraphNodeItem&                                                    node,
                    const SceneGraphPortItem&                                                    port,
                    const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDrop,
                    const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClick) const;
    void renderTooltip(const PortTag& tag, const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const;

    PortTagFactory tagFactory;
};
