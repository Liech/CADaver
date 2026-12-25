#include "Physics/Joint/Ports/JointMotorTargetPort.h"

#include <limits>

JointMotorTargetPort::JointMotorTargetPort()
{
    setName("JointMotor");
}

JointMotorTargetPort::~JointMotorTargetPort() {}

std::string JointMotorTargetPort::getClassName() const
{
    return "JointMotorTargetPort";
}

std::string JointMotorTargetPort::getType() const
{
    return "JointMotor";
}

size_t JointMotorTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender JointMotorTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t JointMotorTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t JointMotorTargetPort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool JointMotorTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 JointMotorTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
