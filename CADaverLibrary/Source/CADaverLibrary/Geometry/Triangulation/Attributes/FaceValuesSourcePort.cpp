#include "Geometry/Triangulation/Attributes/FaceValuesSourcePort.h"

FaceValuesSourcePort::FaceValuesSourcePort()
{
    setName("FaceValues");
}

FaceValuesSourcePort::~FaceValuesSourcePort() {}

std::string FaceValuesSourcePort::getClassName() const
{
    return "FaceValuesSourcePort";
}

std::string FaceValuesSourcePort::getType() const
{
    return "FaceValues";
}

size_t FaceValuesSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender FaceValuesSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t FaceValuesSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t FaceValuesSourcePort::getMaxLinks() const
{
    return 1;
}

glm::dmat4 FaceValuesSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
