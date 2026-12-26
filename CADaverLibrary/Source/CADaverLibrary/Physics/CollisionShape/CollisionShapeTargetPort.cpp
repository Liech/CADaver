#include "Physics/CollisionShape/CollisionShapeTargetPort.h"

CollisionShapeTargetPort::CollisionShapeTargetPort()
{
    setName("Collision Shape");
}

CollisionShapeTargetPort::~CollisionShapeTargetPort() {}

std::string CollisionShapeTargetPort::getClassName() const
{
    return "CollisionShapeTargetPort";
}

std::string CollisionShapeTargetPort::getType() const
{
    return "CollisionShape";
}

size_t CollisionShapeTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender CollisionShapeTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t CollisionShapeTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t CollisionShapeTargetPort::getMaxLinks() const
{
    return 1;
}

bool CollisionShapeTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 CollisionShapeTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
