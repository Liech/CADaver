#include "Geometry/Sdf/Ports/SdfAddPort.h"

#include <limits>

SdfAddPort::SdfAddPort()
{
    setName("Add");
}

SdfAddPort::~SdfAddPort() {}

std::string SdfAddPort::getClassName() const
{
    return "SdfAddPort";
}

std::string SdfAddPort::getType() const
{
    return "Sdf";
}

size_t SdfAddPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SdfAddPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t SdfAddPort::getMaxAttachments() const
{
    return std::numeric_limits<size_t>::max();
}

size_t SdfAddPort::getMaxLinks() const
{
    return 0;
}

bool SdfAddPort::isRoadblock() const
{
    return true;
}

glm::dmat4 SdfAddPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
