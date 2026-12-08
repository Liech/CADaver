#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>

// Default fallback PortTag implementation for unregistered port types.
class DefaultPortTag : public PortTag
{
  public:
    explicit DefaultPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port);
    virtual ~DefaultPortTag();

    bool canAcceptDrop(const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const CADacomb::GUID& draggedNodeId, bool isOutput) const override;
    bool isAttachPort() const override;

    CADacomb::SceneGraph::ConnectionMode getConnectionMode() const override;
    std::string                          getModeLabel() const override;
    size_t                               getConnectionLimit() const override;
    std::string                          getIconName() const override;
    std::string                          getDescription() const override;

    void render() const override;
    bool hasContextMenu(const SceneGraphNodeItem& node) const override;
    void renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const override;

    void computeAttachBinding(GatedDatabase&        gatedDatabase,
                              const CADacomb::GUID& parentNodeId,
                              const CADacomb::GUID& childNodeId,
                              std::vector<double>&  outParentParameters,
                              glm::dmat4&           outLocalOffset) const override;

  private:
    std::shared_ptr<CADacomb::SceneGraph::Port> port;
};
