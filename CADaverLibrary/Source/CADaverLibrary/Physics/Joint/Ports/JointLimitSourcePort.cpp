#include "Physics/Joint/Ports/JointLimitSourcePort.h"

#include <limits>

JointLimitSourcePort::JointLimitSourcePort()
{
    setName("JointLimit");
}

JointLimitSourcePort::~JointLimitSourcePort() {}

std::string JointLimitSourcePort::getClassName() const
{
    return "JointLimitSourcePort";
}

std::string JointLimitSourcePort::getType() const
{
    return "JointLimit";
}

size_t JointLimitSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender JointLimitSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t JointLimitSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t JointLimitSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool JointLimitSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 JointLimitSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
