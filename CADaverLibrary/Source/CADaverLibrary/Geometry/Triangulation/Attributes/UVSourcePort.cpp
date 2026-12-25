#include "Geometry/Triangulation/Attributes/UVSourcePort.h"
#include "Geometry/Triangulation/Attributes/UVTargetPort.h"

UVSourcePort::UVSourcePort()
{
    setName("UV");
}

UVSourcePort::~UVSourcePort() {}

std::string UVSourcePort::getClassName() const
{
    return "UVSourcePort";
}

std::string UVSourcePort::getType() const
{
    return "UV";
}

size_t UVSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender UVSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t UVSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t UVSourcePort::getMaxLinks() const
{
    return 1;
}

bool UVSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 UVSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

bool UVSourcePort::isCompatibleWith(const CADacomb::SceneGraph::Port& other) const
{
    if (!Port::isCompatibleWith(other))
    {
        return false;
    }

    const auto* target = dynamic_cast<const UVTargetPort*>(&other);
    return target != nullptr && cornerCount == target->getCornerCount();
}

size_t UVSourcePort::getCornerCount() const
{
    return cornerCount;
}

void UVSourcePort::setCornerCount(size_t count)
{
    cornerCount = count;
}
