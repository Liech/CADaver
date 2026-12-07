#pragma once

#include "Windows/ProjectExplorer/PortTag/BasePortTag.h"

// PortTag specialization for CurvePort with closest-curve-progress attach binding and parameter tooltip details.
class CurvePortTag : public BasePortTag
{
  public:
    CurvePortTag();
    virtual ~CurvePortTag();

    void computeAttachBinding(GatedDatabase&            gatedDatabase,
                              const CADacomb::GUID&     parentNodeId,
                              const CADacomb::GUID&     childNodeId,
                              const SceneGraphPortItem& parentPort,
                              std::vector<double>&      outParentParameters,
                              glm::dmat4&               outLocalOffset) const override;

  protected:
    void renderTooltipDetails(const SceneGraphPortItem& port, size_t connectionCount, bool isOutput) const override;
};
