#pragma once

#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <string>

// PortTag specialization for spatial Base attach ports with local-offset preservation and child creation menu.
class BasePortTag : public PortTag
{
  public:
    BasePortTag();
    explicit BasePortTag(const std::string& description);
    virtual ~BasePortTag();

    bool                                 shouldDisplay(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const override;
    bool                                 isAttachPort() const override;
    CADacomb::SceneGraph::ConnectionMode getConnectionMode() const override;
    std::string                          getModeLabel() const override;
    size_t                               getConnectionLimit(const SceneGraphPortItem& port, bool isOutput) const override;
    std::string                          getIconName() const override;
    std::string                          getDescription(const SceneGraphPortItem& port) const override;
    bool                                 hasContextMenu(const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
    void                                 renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node, const SceneGraphPortItem& port) const override;
    void                                 computeAttachBinding(GatedDatabase&            gatedDatabase,
                                                              const CADacomb::GUID&     parentNodeId,
                                                              const CADacomb::GUID&     childNodeId,
                                                              const SceneGraphPortItem& parentPort,
                                                              std::vector<double>&      outParentParameters,
                                                              glm::dmat4&               outLocalOffset) const override;

  private:
    std::string description;
};
