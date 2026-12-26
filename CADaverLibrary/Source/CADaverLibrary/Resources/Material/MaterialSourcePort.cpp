#include "Resources/Material/MaterialSourcePort.h"

#include <limits>

MaterialSourcePort::MaterialSourcePort()
{
    setName("Material");
}

MaterialSourcePort::~MaterialSourcePort() {}

std::string MaterialSourcePort::getClassName() const
{
    return "MaterialSourcePort";
}

std::string MaterialSourcePort::getType() const
{
    return "Material";
}

size_t MaterialSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender MaterialSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t MaterialSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t MaterialSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool MaterialSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 MaterialSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
