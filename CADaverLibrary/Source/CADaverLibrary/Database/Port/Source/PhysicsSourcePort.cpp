#include "Database/Port/Source/PhysicsSourcePort.h"

PhysicsSourcePort::PhysicsSourcePort()
{
    setName("Physics");
}

PhysicsSourcePort::~PhysicsSourcePort() {}

std::string PhysicsSourcePort::getClassName() const
{
    return "PhysicsSourcePort";
}

std::string PhysicsSourcePort::getType() const
{
    return "Physics";
}

size_t PhysicsSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender PhysicsSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t PhysicsSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t PhysicsSourcePort::getMaxLinks() const
{
    return 1;
}

glm::dmat4 PhysicsSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
