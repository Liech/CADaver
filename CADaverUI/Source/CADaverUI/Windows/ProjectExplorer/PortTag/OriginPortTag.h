#pragma once

#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>

namespace CADacomb::SceneGraph
{
    class OriginPort;
}

// PortTag specialization for OriginPort male attach connectors used to mount an asset onto a parent Base port.
class OriginPortTag final : public PortTag
{
  public:
    explicit OriginPortTag(const std::shared_ptr<CADacomb::SceneGraph::OriginPort>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView);
    virtual ~OriginPortTag();

    bool                                 isAttachPort() const override;
    CADacomb::SceneGraph::ConnectionMode getConnectionMode() const override;
    std::string                          getModeLabel() const override;
    size_t                               getConnectionLimit() const override;
    std::string                          getIconName() const override;
    std::string                          getDescription() const override;

    void render() const override;
    void handleDragDrop(Windows& windows) const override;
    bool hasContextMenu() const override;
    void renderContextMenu(Windows& windows) const override;

  private:
    std::shared_ptr<CADacomb::SceneGraph::OriginPort> port;
};
