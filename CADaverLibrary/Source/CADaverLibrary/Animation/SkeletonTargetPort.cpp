#include "Animation/SkeletonTargetPort.h"
#include "Animation/SkeletonSourcePort.h"

SkeletonTargetPort::SkeletonTargetPort()
{
    setName("Skeleton");
}

SkeletonTargetPort::~SkeletonTargetPort() {}

std::string SkeletonTargetPort::getClassName() const
{
    return "SkeletonTargetPort";
}

std::string SkeletonTargetPort::getType() const
{
    return "Skeleton";
}

size_t SkeletonTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SkeletonTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t SkeletonTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t SkeletonTargetPort::getMaxLinks() const
{
    return 1;
}

bool SkeletonTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 SkeletonTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

bool SkeletonTargetPort::isCompatibleWith(const CADacomb::SceneGraph::Port& other) const
{
    if (!Port::isCompatibleWith(other))
    {
        return false;
    }

    const auto* source = dynamic_cast<const SkeletonSourcePort*>(&other);
    return source != nullptr && requiredJointCount <= source->getJointCount();
}

size_t SkeletonTargetPort::getRequiredJointCount() const
{
    return requiredJointCount;
}

void SkeletonTargetPort::setRequiredJointCount(size_t count)
{
    requiredJointCount = count;
}
