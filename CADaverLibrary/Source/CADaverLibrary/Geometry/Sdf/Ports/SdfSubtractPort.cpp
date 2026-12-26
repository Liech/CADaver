#include "Geometry/Sdf/Ports/SdfSubtractPort.h"

#include <limits>

SdfSubtractPort::SdfSubtractPort()
{
    setName("Subtract");
}

SdfSubtractPort::~SdfSubtractPort() {}

std::string SdfSubtractPort::getClassName() const
{
    return "SdfSubtractPort";
}

std::string SdfSubtractPort::getType() const
{
    return "Sdf";
}

size_t SdfSubtractPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SdfSubtractPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t SdfSubtractPort::getMaxAttachments() const
{
    return std::numeric_limits<size_t>::max();
}

size_t SdfSubtractPort::getMaxLinks() const
{
    return 0;
}

bool SdfSubtractPort::isRoadblock() const
{
    return true;
}

glm::dmat4 SdfSubtractPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
