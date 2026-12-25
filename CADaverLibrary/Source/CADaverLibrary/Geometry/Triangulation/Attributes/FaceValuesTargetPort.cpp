#include "Geometry/Triangulation/Attributes/FaceValuesTargetPort.h"

FaceValuesTargetPort::FaceValuesTargetPort()
{
    setName("FaceValues");
}

FaceValuesTargetPort::~FaceValuesTargetPort() {}

std::string FaceValuesTargetPort::getClassName() const
{
    return "FaceValuesTargetPort";
}

std::string FaceValuesTargetPort::getType() const
{
    return "FaceValues";
}

size_t FaceValuesTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender FaceValuesTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t FaceValuesTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t FaceValuesTargetPort::getMaxLinks() const
{
    return 1;
}

bool FaceValuesTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 FaceValuesTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

size_t FaceValuesTargetPort::getFaceCount() const
{
    return faceCount;
}

void FaceValuesTargetPort::setFaceCount(size_t count)
{
    faceCount = count;
}
