#include "Resources/ColorTable/ColorTableTargetPort.h"

ColorTableTargetPort::ColorTableTargetPort()
{
    setName("ColorTable");
}

ColorTableTargetPort::~ColorTableTargetPort() {}

std::string ColorTableTargetPort::getClassName() const
{
    return "ColorTableTargetPort";
}

std::string ColorTableTargetPort::getType() const
{
    return "ColorTable";
}

size_t ColorTableTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender ColorTableTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t ColorTableTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t ColorTableTargetPort::getMaxLinks() const
{
    return 1;
}

bool ColorTableTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 ColorTableTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
