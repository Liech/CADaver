#include "Physics/SoftBody/SoftBodyTargetPort.h"

SoftBodyTargetPort::SoftBodyTargetPort()
{
    setName("Soft Body");
}

SoftBodyTargetPort::~SoftBodyTargetPort() {}

std::string SoftBodyTargetPort::getClassName() const
{
    return "SoftBodyTargetPort";
}

std::string SoftBodyTargetPort::getType() const
{
    return "SoftBody";
}

size_t SoftBodyTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SoftBodyTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t SoftBodyTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t SoftBodyTargetPort::getMaxLinks() const
{
    return 1;
}

bool SoftBodyTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 SoftBodyTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
