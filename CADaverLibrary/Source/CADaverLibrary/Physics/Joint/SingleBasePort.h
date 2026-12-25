#pragma once

#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"

// Female BasePort limited to a single Attach or Link entry (used as a JointAsset's Child port).
class SingleBasePort : public CADacomb::SceneGraph::BasePort
{
  public:
    SingleBasePort();
    virtual ~SingleBasePort();

    std::string getClassName() const override;
    size_t      getMaxAttachments() const override;
    size_t      getMaxLinks() const override;
    size_t      getMaxConnections() const override;
};
