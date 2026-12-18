#pragma once

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>

// PortTag specialization for JointLimit ports providing JointLimit creation action.
class JointLimitPortTag : public PortTag
{
  public:
    explicit JointLimitPortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~JointLimitPortTag();

    bool                                 isAttachPort() const override;
    CADacomb::SceneGraph::ConnectionMode getConnectionMode() const override;
    std::string                          getModeLabel() const override;
    size_t                               getConnectionLimit() const override;
    std::string                          getIconName() const override;
    std::string                          getDescription() const override;

    void render() const override;
    void handleDragDrop() const override;
    bool hasContextMenu() const override;
    void renderContextMenu(Windows& windows) const override;

  private:
    std::shared_ptr<CADacomb::SceneGraph::Port> port;
};
