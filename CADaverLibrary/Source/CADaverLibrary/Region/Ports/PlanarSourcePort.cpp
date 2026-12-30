#include "Region/Ports/PlanarSourcePort.h"

#include <limits>

PlanarSourcePort::PlanarSourcePort()
{
    setName("Planar");
}

PlanarSourcePort::~PlanarSourcePort() {}

std::string PlanarSourcePort::getClassName() const
{
    return "PlanarSourcePort";
}

std::string PlanarSourcePort::getType() const
{
    return "Planar";
}

size_t PlanarSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender PlanarSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t PlanarSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t PlanarSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool PlanarSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 PlanarSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
