#pragma once

#include "CADacomb/Util/GUID.h"

#include <functional>
#include <imgui.h>
#include <string>

class SceneGraphNodeItem;
class SceneGraphPortItem;
class SceneGraphViewModel;
class SvgIconRenderer;

// Renders non-full ports of a SceneGraphNodeItem as compact icon pills with tooltips and drop targets.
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

  private:
    size_t      countOutputConnections(const SceneGraphViewModel& model, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const;
    size_t      countInputConnections(const SceneGraphViewModel& model, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const;
    bool        isPortFull(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const;
    std::string buildPortTooltip(const SceneGraphPortItem& port, size_t connectionCount) const;
    std::string resolvePortIconName(const SceneGraphPortItem& port) const;
    float       computePillWidth(const SceneGraphPortItem& port, size_t connectionCount) const;
    ImU32       computeContrastingTextColor(ImU32 backgroundColor) const;
    void        renderPill(const std::string&                                                           pillId,
                           const std::string&                                                           iconName,
                           const std::string&                                                           tooltip,
                           size_t                                                                       connectionCount,
                           ImU32                                                                        color,
                           SvgIconRenderer&                                                             iconRenderer,
                           const SceneGraphNodeItem&                                                    node,
                           const SceneGraphPortItem&                                                    port,
                           const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDrop,
                           const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClick) const;
};
