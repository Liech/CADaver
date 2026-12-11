#pragma once

#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>

// PortTag specialization for OriginPort male attach connectors used to mount an asset onto a parent Base port.
class OriginPortTag : public PortTag
{
  public:
    explicit OriginPortTag(const std::shared_ptr<CADacomb::SceneGraph::OriginPort>& port);
    virtual ~OriginPortTag();

    bool                                 isAttachPort() const override;
    CADacomb::SceneGraph::ConnectionMode getConnectionMode() const override;
    std::string                          getModeLabel() const override;
    size_t                               getConnectionLimit() const override;
    std::string                          getIconName() const override;
    std::string                          getDescription() const override;
    ImU32                                getColor() const override;

    void render() const override;
    void handleDragDrop(GatedDatabase& gatedDatabase) const override;
    bool hasContextMenu() const override;
    void renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const override;

  private:
    std::shared_ptr<CADacomb::SceneGraph::OriginPort> port;
};
