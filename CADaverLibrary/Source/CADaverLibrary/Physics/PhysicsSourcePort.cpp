#include "Physics/PhysicsSourcePort.h"
#include "Physics/PhysicsTargetPort.h"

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

bool PhysicsSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 PhysicsSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

bool PhysicsSourcePort::isCompatibleWith(const CADacomb::SceneGraph::Port& other) const
{
    if (!Port::isCompatibleWith(other))
    {
        return false;
    }

    if (!requiresSoftBodySupport)
    {
        return true;
    }

    const auto* target = dynamic_cast<const PhysicsTargetPort*>(&other);
    return target != nullptr && target->getSupportsSoftBody();
}

bool PhysicsSourcePort::getRequiresSoftBodySupport() const
{
    return requiresSoftBodySupport;
}

void PhysicsSourcePort::setRequiresSoftBodySupport(bool requiresSupport)
{
    requiresSoftBodySupport = requiresSupport;
}
