#include "Resources/Number/NumberTargetPort.h"

#include <limits>

NumberTargetPort::NumberTargetPort()
{
    setName("Numbers");
}

NumberTargetPort::~NumberTargetPort() {}

std::string NumberTargetPort::getClassName() const
{
    return "NumberTargetPort";
}

std::string NumberTargetPort::getType() const
{
    return "Number";
}

size_t NumberTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender NumberTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t NumberTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t NumberTargetPort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool NumberTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 NumberTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
