#include "Region/Ports/VolumeSourcePort.h"

#include <limits>

VolumeSourcePort::VolumeSourcePort()
{
    setName("Volume");
}

VolumeSourcePort::~VolumeSourcePort() {}

std::string VolumeSourcePort::getClassName() const
{
    return "VolumeSourcePort";
}

std::string VolumeSourcePort::getType() const
{
    return "Volume";
}

size_t VolumeSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender VolumeSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t VolumeSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t VolumeSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool VolumeSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 VolumeSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
