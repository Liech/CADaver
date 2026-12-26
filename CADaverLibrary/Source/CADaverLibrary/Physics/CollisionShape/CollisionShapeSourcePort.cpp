#include "Physics/CollisionShape/CollisionShapeSourcePort.h"

#include <limits>

CollisionShapeSourcePort::CollisionShapeSourcePort()
{
    setName("Collision Shape");
}

CollisionShapeSourcePort::~CollisionShapeSourcePort() {}

std::string CollisionShapeSourcePort::getClassName() const
{
    return "CollisionShapeSourcePort";
}

std::string CollisionShapeSourcePort::getType() const
{
    return "CollisionShape";
}

size_t CollisionShapeSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender CollisionShapeSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t CollisionShapeSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t CollisionShapeSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool CollisionShapeSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 CollisionShapeSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
