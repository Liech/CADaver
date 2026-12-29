#pragma once

#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>
#include <string>

namespace CADacomb::SceneGraph
{
    class Port;
}

// Configurable Link-mode PortTag holding icon and description metadata.
class LinkPortTag final : public PortTag
{
  public:
    LinkPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, const std::string& iconName, const std::string& description, GatedDatabase& gatedDatabase, const ProjectReadView& readView);
    virtual ~LinkPortTag();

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
    std::string                                 iconName;
    std::string                                 description;
};
