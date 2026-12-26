#include "Physics/SoftBody/SoftBodySourcePort.h"

SoftBodySourcePort::SoftBodySourcePort()
{
    setName("Soft Body");
}

SoftBodySourcePort::~SoftBodySourcePort() {}

std::string SoftBodySourcePort::getClassName() const
{
    return "SoftBodySourcePort";
}

std::string SoftBodySourcePort::getType() const
{
    return "SoftBody";
}

size_t SoftBodySourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SoftBodySourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t SoftBodySourcePort::getMaxAttachments() const
{
    return 0;
}

size_t SoftBodySourcePort::getMaxLinks() const
{
    return 1;
}

bool SoftBodySourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 SoftBodySourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
