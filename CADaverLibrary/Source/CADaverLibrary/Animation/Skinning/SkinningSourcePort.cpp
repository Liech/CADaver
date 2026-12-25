#include "Animation/Skinning/SkinningSourcePort.h"
#include "Animation/Skinning/SkinningTargetPort.h"

SkinningSourcePort::SkinningSourcePort()
{
    setName("Skinning");
}

SkinningSourcePort::~SkinningSourcePort() {}

std::string SkinningSourcePort::getClassName() const
{
    return "SkinningSourcePort";
}

std::string SkinningSourcePort::getType() const
{
    return "Skinning";
}

size_t SkinningSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SkinningSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t SkinningSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t SkinningSourcePort::getMaxLinks() const
{
    return 1;
}

bool SkinningSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 SkinningSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

bool SkinningSourcePort::isCompatibleWith(const CADacomb::SceneGraph::Port& other) const
{
    if (!Port::isCompatibleWith(other))
    {
        return false;
    }

    const auto* target = dynamic_cast<const SkinningTargetPort*>(&other);
    return target != nullptr && vertexCount == target->getVertexCount();
}

size_t SkinningSourcePort::getVertexCount() const
{
    return vertexCount;
}

void SkinningSourcePort::setVertexCount(size_t count)
{
    vertexCount = count;
}
