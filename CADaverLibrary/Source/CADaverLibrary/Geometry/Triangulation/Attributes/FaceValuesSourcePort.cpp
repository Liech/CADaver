#include "Geometry/Triangulation/Attributes/FaceValuesSourcePort.h"
#include "Geometry/Triangulation/Attributes/FaceValuesTargetPort.h"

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

bool FaceValuesSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 FaceValuesSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

bool FaceValuesSourcePort::isCompatibleWith(const CADacomb::SceneGraph::Port& other) const
{
    if (!Port::isCompatibleWith(other))
    {
        return false;
    }

    const auto* target = dynamic_cast<const FaceValuesTargetPort*>(&other);
    return target != nullptr && faceCount == target->getFaceCount();
}

size_t FaceValuesSourcePort::getFaceCount() const
{
    return faceCount;
}

void FaceValuesSourcePort::setFaceCount(size_t count)
{
    faceCount = count;
}
