#include "Physics/Joint/Ports/JointLimitTargetPort.h"

#include <limits>

JointLimitTargetPort::JointLimitTargetPort()
{
    setName("JointLimit");
}

JointLimitTargetPort::~JointLimitTargetPort() {}

std::string JointLimitTargetPort::getClassName() const
{
    return "JointLimitTargetPort";
}

std::string JointLimitTargetPort::getType() const
{
    return "JointLimit";
}

size_t JointLimitTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender JointLimitTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t JointLimitTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t JointLimitTargetPort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool JointLimitTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 JointLimitTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
