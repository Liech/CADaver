#include "Physics/Joint/Ports/JointBreakSourcePort.h"

#include <limits>

JointBreakSourcePort::JointBreakSourcePort()
{
    setName("JointBreak");
}

JointBreakSourcePort::~JointBreakSourcePort() {}

std::string JointBreakSourcePort::getClassName() const
{
    return "JointBreakSourcePort";
}

std::string JointBreakSourcePort::getType() const
{
    return "JointBreak";
}

size_t JointBreakSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender JointBreakSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t JointBreakSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t JointBreakSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool JointBreakSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 JointBreakSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
