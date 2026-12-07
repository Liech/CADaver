#pragma once

#include "Windows/ProjectExplorer/PortTag/BasePortTag.h"

// PortTag specialization for FixedPort immutable transform connectors without local offset preservation.
class FixedPortTag : public BasePortTag
{
  public:
    FixedPortTag();
    virtual ~FixedPortTag();

    void computeAttachBinding(GatedDatabase&            gatedDatabase,
                              const CADacomb::GUID&     parentNodeId,
                              const CADacomb::GUID&     childNodeId,
                              const SceneGraphPortItem& parentPort,
                              std::vector<double>&      outParentParameters,
                              glm::dmat4&               outLocalOffset) const override;
};
