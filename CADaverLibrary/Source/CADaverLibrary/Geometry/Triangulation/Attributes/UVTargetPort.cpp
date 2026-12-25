#include "Geometry/Triangulation/Attributes/UVTargetPort.h"

UVTargetPort::UVTargetPort()
{
    setName("UV");
}

UVTargetPort::~UVTargetPort() {}

std::string UVTargetPort::getClassName() const
{
    return "UVTargetPort";
}

std::string UVTargetPort::getType() const
{
    return "UV";
}

size_t UVTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender UVTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t UVTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t UVTargetPort::getMaxLinks() const
{
    return 1;
}

bool UVTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 UVTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

size_t UVTargetPort::getCornerCount() const
{
    return cornerCount;
}

void UVTargetPort::setCornerCount(size_t count)
{
    cornerCount = count;
}
