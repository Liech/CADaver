#include "Animation/AnimationSourcePort.h"

#include <limits>

AnimationSourcePort::AnimationSourcePort()
{
    setName("Animation");
}

AnimationSourcePort::~AnimationSourcePort() {}

std::string AnimationSourcePort::getClassName() const
{
    return "AnimationSourcePort";
}

std::string AnimationSourcePort::getType() const
{
    return "Animation";
}

size_t AnimationSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender AnimationSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t AnimationSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t AnimationSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool AnimationSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 AnimationSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
