#include "Windows/ProjectExplorer/PortTag/FixedPortTag.h"

FixedPortTag::FixedPortTag()
  : BasePortTag("Attaches child assets at a fixed local transformation.")
{
}

FixedPortTag::~FixedPortTag() {}

void FixedPortTag::computeAttachBinding(GatedDatabase&            gatedDatabase,
                                        const CADacomb::GUID&     parentNodeId,
                                        const CADacomb::GUID&     childNodeId,
                                        const SceneGraphPortItem& parentPort,
                                        std::vector<double>&      outParentParameters,
                                        glm::dmat4&               outLocalOffset) const
{
    PortTag::computeAttachBinding(gatedDatabase, parentNodeId, childNodeId, parentPort, outParentParameters, outLocalOffset);
}
