#include "Geometry/Triangulation/Attributes/UVSourcePort.h"

UVSourcePort::UVSourcePort()
{
    setName("UV");
}

UVSourcePort::~UVSourcePort() {}

std::string UVSourcePort::getClassName() const
{
    return "UVSourcePort";
}

std::string UVSourcePort::getType() const
{
    return "UV";
}

size_t UVSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender UVSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t UVSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t UVSourcePort::getMaxLinks() const
{
    return 1;
}

glm::dmat4 UVSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
