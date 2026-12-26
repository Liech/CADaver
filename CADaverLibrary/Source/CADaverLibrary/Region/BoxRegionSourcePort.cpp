#include "Region/BoxRegionSourcePort.h"

#include <limits>

BoxRegionSourcePort::BoxRegionSourcePort()
{
    setName("BoxRegion");
}

BoxRegionSourcePort::~BoxRegionSourcePort() {}

std::string BoxRegionSourcePort::getClassName() const
{
    return "BoxRegionSourcePort";
}

std::string BoxRegionSourcePort::getType() const
{
    return "BoxRegion";
}

size_t BoxRegionSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender BoxRegionSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t BoxRegionSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t BoxRegionSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool BoxRegionSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 BoxRegionSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
