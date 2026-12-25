#include "Resources/Texture/TextureTargetPort.h"

TextureTargetPort::TextureTargetPort()
{
    setName("Texture");
}

TextureTargetPort::~TextureTargetPort() {}

std::string TextureTargetPort::getClassName() const
{
    return "TextureTargetPort";
}

std::string TextureTargetPort::getType() const
{
    return "Texture";
}

size_t TextureTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender TextureTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t TextureTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t TextureTargetPort::getMaxLinks() const
{
    return 1;
}

bool TextureTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 TextureTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
