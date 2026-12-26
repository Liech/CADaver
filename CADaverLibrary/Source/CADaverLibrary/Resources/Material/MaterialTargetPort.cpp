#include "Resources/Material/MaterialTargetPort.h"

MaterialTargetPort::MaterialTargetPort()
{
    setName("Material");
}

MaterialTargetPort::~MaterialTargetPort() {}

std::string MaterialTargetPort::getClassName() const
{
    return "MaterialTargetPort";
}

std::string MaterialTargetPort::getType() const
{
    return "Material";
}

size_t MaterialTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender MaterialTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t MaterialTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t MaterialTargetPort::getMaxLinks() const
{
    return 1;
}

bool MaterialTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 MaterialTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
