#include "Database/Port/Target/AnimationTargetPort.h"

#include <limits>

AnimationTargetPort::AnimationTargetPort()
{
    setName("Animation");
}

AnimationTargetPort::~AnimationTargetPort() {}

std::string AnimationTargetPort::getClassName() const
{
    return "AnimationTargetPort";
}

std::string AnimationTargetPort::getType() const
{
    return "Animation";
}

size_t AnimationTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender AnimationTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t AnimationTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t AnimationTargetPort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

glm::dmat4 AnimationTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
