#include "Region/Rect/RectRegionSourcePort.h"

#include <limits>

RectRegionSourcePort::RectRegionSourcePort()
{
    setName("RectRegion");
}

RectRegionSourcePort::~RectRegionSourcePort() {}

std::string RectRegionSourcePort::getClassName() const
{
    return "RectRegionSourcePort";
}

std::string RectRegionSourcePort::getType() const
{
    return "RectRegion";
}

size_t RectRegionSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender RectRegionSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t RectRegionSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t RectRegionSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool RectRegionSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 RectRegionSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
