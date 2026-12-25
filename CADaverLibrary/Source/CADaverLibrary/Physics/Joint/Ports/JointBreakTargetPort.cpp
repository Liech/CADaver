#include "Physics/Joint/Ports/JointBreakTargetPort.h"

JointBreakTargetPort::JointBreakTargetPort()
{
    setName("JointBreak");
}

JointBreakTargetPort::~JointBreakTargetPort() {}

std::string JointBreakTargetPort::getClassName() const
{
    return "JointBreakTargetPort";
}

std::string JointBreakTargetPort::getType() const
{
    return "JointBreak";
}

size_t JointBreakTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender JointBreakTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t JointBreakTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t JointBreakTargetPort::getMaxLinks() const
{
    return 1;
}

bool JointBreakTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 JointBreakTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
