#include "Resources/Number/NumberSourcePort.h"

#include <limits>

NumberSourcePort::NumberSourcePort()
{
    setName("Number");
}

NumberSourcePort::~NumberSourcePort() {}

std::string NumberSourcePort::getClassName() const
{
    return "NumberSourcePort";
}

std::string NumberSourcePort::getType() const
{
    return "Number";
}

size_t NumberSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender NumberSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t NumberSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t NumberSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool NumberSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 NumberSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
