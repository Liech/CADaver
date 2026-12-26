#include "Geometry/Sdf/Ports/SdfSourcePort.h"

SdfSourcePort::SdfSourcePort()
{
    setName("SdfChild");
}

SdfSourcePort::~SdfSourcePort() {}

std::string SdfSourcePort::getClassName() const
{
    return "SdfSourcePort";
}

std::string SdfSourcePort::getType() const
{
    return "Sdf";
}

size_t SdfSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SdfSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t SdfSourcePort::getMaxAttachments() const
{
    return 1;
}

size_t SdfSourcePort::getMaxLinks() const
{
    return 0;
}

bool SdfSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 SdfSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
