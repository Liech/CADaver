#pragma once

#include "CADacomb/Scene/SceneGraph/Port/FixedPort.h"
#include "Windows/ProjectExplorer/PortTag/BasePortTag.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>

// PortTag specialization for FixedPort immutable transform connectors without local offset preservation.
class FixedPortTag : public PortTag
{
  public:
    explicit FixedPortTag(const std::shared_ptr<CADacomb::SceneGraph::FixedPort>& port);
    virtual ~FixedPortTag();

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
    std::shared_ptr<CADacomb::SceneGraph::FixedPort> port;
    BasePortTag                                      baseTag;
};
