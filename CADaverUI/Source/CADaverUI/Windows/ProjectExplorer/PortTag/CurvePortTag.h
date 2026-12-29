#pragma once

#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>

class CurvePort;

// PortTag specialization for CurvePort with closest-curve-progress attach binding and parameter tooltip details.
class CurvePortTag final : public PortTag
{
  public:
    explicit CurvePortTag(const std::shared_ptr<CurvePort>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView);
    virtual ~CurvePortTag();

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
    std::shared_ptr<CurvePort> port;
};
