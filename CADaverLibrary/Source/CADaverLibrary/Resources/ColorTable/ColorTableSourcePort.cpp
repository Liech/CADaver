#include "Resources/ColorTable/ColorTableSourcePort.h"

#include <limits>

ColorTableSourcePort::ColorTableSourcePort()
{
    setName("ColorTable");
}

ColorTableSourcePort::~ColorTableSourcePort() {}

std::string ColorTableSourcePort::getClassName() const
{
    return "ColorTableSourcePort";
}

std::string ColorTableSourcePort::getType() const
{
    return "ColorTable";
}

size_t ColorTableSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender ColorTableSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t ColorTableSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t ColorTableSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool ColorTableSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 ColorTableSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
