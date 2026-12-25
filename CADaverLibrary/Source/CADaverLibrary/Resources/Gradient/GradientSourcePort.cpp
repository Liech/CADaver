#include "Resources/Gradient/GradientSourcePort.h"

#include <limits>

GradientSourcePort::GradientSourcePort()
{
    setName("Gradient");
}

GradientSourcePort::~GradientSourcePort() {}

std::string GradientSourcePort::getClassName() const
{
    return "GradientSourcePort";
}

std::string GradientSourcePort::getType() const
{
    return "Gradient";
}

size_t GradientSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender GradientSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t GradientSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t GradientSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool GradientSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 GradientSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
