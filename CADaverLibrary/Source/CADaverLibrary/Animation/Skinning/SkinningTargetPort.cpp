#include "Animation/Skinning/SkinningTargetPort.h"

SkinningTargetPort::SkinningTargetPort()
{
    setName("Skinning");
}

SkinningTargetPort::~SkinningTargetPort() {}

std::string SkinningTargetPort::getClassName() const
{
    return "SkinningTargetPort";
}

std::string SkinningTargetPort::getType() const
{
    return "Skinning";
}

size_t SkinningTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SkinningTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t SkinningTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t SkinningTargetPort::getMaxLinks() const
{
    return 1;
}

bool SkinningTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 SkinningTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

size_t SkinningTargetPort::getVertexCount() const
{
    return vertexCount;
}

void SkinningTargetPort::setVertexCount(size_t count)
{
    vertexCount = count;
}
