#include "Region/BoxRegionTargetPort.h"

BoxRegionTargetPort::BoxRegionTargetPort()
{
    setName("BoxRegion");
}

BoxRegionTargetPort::~BoxRegionTargetPort() {}

std::string BoxRegionTargetPort::getClassName() const
{
    return "BoxRegionTargetPort";
}

std::string BoxRegionTargetPort::getType() const
{
    return "BoxRegion";
}

size_t BoxRegionTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender BoxRegionTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t BoxRegionTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t BoxRegionTargetPort::getMaxLinks() const
{
    return 1;
}

bool BoxRegionTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 BoxRegionTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
