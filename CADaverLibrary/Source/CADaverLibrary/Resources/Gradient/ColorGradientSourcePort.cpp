#include "Resources/Gradient/ColorGradientSourcePort.h"

#include <limits>

ColorGradientSourcePort::ColorGradientSourcePort()
{
    setName("ColorGradient");
}

ColorGradientSourcePort::~ColorGradientSourcePort() {}

std::string ColorGradientSourcePort::getClassName() const
{
    return "ColorGradientSourcePort";
}

std::string ColorGradientSourcePort::getType() const
{
    return "ColorGradient";
}

size_t ColorGradientSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender ColorGradientSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t ColorGradientSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t ColorGradientSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool ColorGradientSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 ColorGradientSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
