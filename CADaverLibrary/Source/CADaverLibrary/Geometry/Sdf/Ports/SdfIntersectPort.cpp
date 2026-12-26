#include "Geometry/Sdf/Ports/SdfIntersectPort.h"

#include <limits>

SdfIntersectPort::SdfIntersectPort()
{
    setName("Intersect");
}

SdfIntersectPort::~SdfIntersectPort() {}

std::string SdfIntersectPort::getClassName() const
{
    return "SdfIntersectPort";
}

std::string SdfIntersectPort::getType() const
{
    return "Sdf";
}

size_t SdfIntersectPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SdfIntersectPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t SdfIntersectPort::getMaxAttachments() const
{
    return std::numeric_limits<size_t>::max();
}

size_t SdfIntersectPort::getMaxLinks() const
{
    return 0;
}

bool SdfIntersectPort::isRoadblock() const
{
    return true;
}

glm::dmat4 SdfIntersectPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
