#pragma once

#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>

namespace CADacomb::SceneGraph
{
    class Port;
}

// PortTag specialization for spatial Base attach ports with local-offset preservation and child creation menu.
class BasePortTag final : public PortTag
{
  public:
    explicit BasePortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView);
    virtual ~BasePortTag();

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
    std::shared_ptr<CADacomb::SceneGraph::Port> port;
};
