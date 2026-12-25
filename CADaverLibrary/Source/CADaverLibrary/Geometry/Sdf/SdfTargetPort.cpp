#include "Geometry/Sdf/SdfTargetPort.h"

#include <limits>

SdfTargetPort::SdfTargetPort()
{
    setName("SdfChildren");
}

SdfTargetPort::~SdfTargetPort() {}

std::string SdfTargetPort::getClassName() const
{
    return "SdfTargetPort";
}

std::string SdfTargetPort::getType() const
{
    return "Sdf";
}

size_t SdfTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SdfTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t SdfTargetPort::getMaxAttachments() const
{
    return std::numeric_limits<size_t>::max();
}

size_t SdfTargetPort::getMaxLinks() const
{
    return 0;
}

bool SdfTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 SdfTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
