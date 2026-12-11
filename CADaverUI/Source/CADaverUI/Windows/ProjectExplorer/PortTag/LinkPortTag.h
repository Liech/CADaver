#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>
#include <string>

// Configurable Link-mode PortTag holding icon and description metadata.
class LinkPortTag : public PortTag
{
  public:
    LinkPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, const std::string& iconName, const std::string& description);
    virtual ~LinkPortTag();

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
    std::shared_ptr<CADacomb::SceneGraph::Port> port;
    std::string                                 iconName;
    std::string                                 description;
};
