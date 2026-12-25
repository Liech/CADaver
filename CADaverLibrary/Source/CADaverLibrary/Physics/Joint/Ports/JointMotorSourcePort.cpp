#include "Physics/Joint/Ports/JointMotorSourcePort.h"

#include <limits>

JointMotorSourcePort::JointMotorSourcePort()
{
    setName("JointMotor");
}

JointMotorSourcePort::~JointMotorSourcePort() {}

std::string JointMotorSourcePort::getClassName() const
{
    return "JointMotorSourcePort";
}

std::string JointMotorSourcePort::getType() const
{
    return "JointMotor";
}

size_t JointMotorSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender JointMotorSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t JointMotorSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t JointMotorSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool JointMotorSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 JointMotorSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
