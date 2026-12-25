#include "Resources/Gradient/GradientTargetPort.h"

#include <limits>

GradientTargetPort::GradientTargetPort()
{
    setName("Gradients");
}

GradientTargetPort::~GradientTargetPort() {}

std::string GradientTargetPort::getClassName() const
{
    return "GradientTargetPort";
}

std::string GradientTargetPort::getType() const
{
    return "Gradient";
}

size_t GradientTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender GradientTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t GradientTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t GradientTargetPort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool GradientTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 GradientTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
