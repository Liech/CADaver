#pragma once

#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>

// PortTag specialization for CollisionShape link ports with context menu action to create and link a CollisionShapeResource.
class CollisionShapePortTag final : public PortTag
{
  public:
    explicit CollisionShapePortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView);
    virtual ~CollisionShapePortTag();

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
