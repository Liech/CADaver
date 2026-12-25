#include "Physics/PhysicsTargetPort.h"

PhysicsTargetPort::PhysicsTargetPort()
{
    setName("Physics");
}

PhysicsTargetPort::~PhysicsTargetPort() {}

std::string PhysicsTargetPort::getClassName() const
{
    return "PhysicsTargetPort";
}

std::string PhysicsTargetPort::getType() const
{
    return "Physics";
}

size_t PhysicsTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender PhysicsTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t PhysicsTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t PhysicsTargetPort::getMaxLinks() const
{
    return 1;
}

bool PhysicsTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 PhysicsTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

bool PhysicsTargetPort::getSupportsSoftBody() const
{
    return supportsSoftBody;
}

void PhysicsTargetPort::setSupportsSoftBody(bool supports)
{
    supportsSoftBody = supports;
}
