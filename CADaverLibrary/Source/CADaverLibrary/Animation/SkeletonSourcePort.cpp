#include "Animation/SkeletonSourcePort.h"

#include <limits>

SkeletonSourcePort::SkeletonSourcePort()
{
    setName("Skeleton");
}

SkeletonSourcePort::~SkeletonSourcePort() {}

std::string SkeletonSourcePort::getClassName() const
{
    return "SkeletonSourcePort";
}

std::string SkeletonSourcePort::getType() const
{
    return "Skeleton";
}

size_t SkeletonSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SkeletonSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t SkeletonSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t SkeletonSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool SkeletonSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 SkeletonSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

size_t SkeletonSourcePort::getJointCount() const
{
    return jointCount;
}

void SkeletonSourcePort::setJointCount(size_t count)
{
    jointCount = count;
}
