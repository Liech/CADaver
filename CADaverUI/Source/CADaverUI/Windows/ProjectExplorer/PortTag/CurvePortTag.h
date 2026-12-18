#pragma once

#include "Geometry/Curve/CurvePort.h"
#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include <memory>

// PortTag specialization for CurvePort with closest-curve-progress attach binding and parameter tooltip details.
class CurvePortTag : public PortTag
{
  public:
    explicit CurvePortTag(const std::shared_ptr<CurvePort>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~CurvePortTag();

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
    std::shared_ptr<CurvePort> port;
};
