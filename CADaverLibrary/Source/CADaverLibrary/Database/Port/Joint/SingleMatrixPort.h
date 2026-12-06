#pragma once

#include "CADacomb/Scene/SceneGraph/Port/MatrixPort.h"

// Female Base MatrixPort limited to a single Attach or Link entry (used as a JointAsset's Child port).
class SingleMatrixPort : public CADacomb::SceneGraph::MatrixPort
{
  public:
    SingleMatrixPort();
    virtual ~SingleMatrixPort();

    std::string getClassName() const override;
    size_t      getMaxAttachments() const override;
    size_t      getMaxLinks() const override;
};
