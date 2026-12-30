#include "Region/Rect/RectRegionTargetPort.h"

RectRegionTargetPort::RectRegionTargetPort()
{
    setName("RectRegion");
}

RectRegionTargetPort::~RectRegionTargetPort() {}

std::string RectRegionTargetPort::getClassName() const
{
    return "RectRegionTargetPort";
}

std::string RectRegionTargetPort::getType() const
{
    return "RectRegion";
}

size_t RectRegionTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender RectRegionTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t RectRegionTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t RectRegionTargetPort::getMaxLinks() const
{
    return 1;
}

bool RectRegionTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 RectRegionTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
