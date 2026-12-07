#pragma once

#include "CADacomb/Util/GUID.h"
#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"

#include <cstddef>
#include <functional>

class SceneGraphNodeItem;
class SceneGraphPortItem;
class SceneGraphViewModel;
class SvgIconRenderer;

// Lays out and renders visible ports of a SceneGraphNodeItem using PortTagFactory.
class PortTagRenderer
{
  public:
    PortTagRenderer();
    virtual ~PortTagRenderer();

    void                  render(const SceneGraphViewModel&                                                   model,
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

    PortTagFactory tagFactory;
};
