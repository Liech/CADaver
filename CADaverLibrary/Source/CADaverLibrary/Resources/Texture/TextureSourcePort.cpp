#include "Resources/Texture/TextureSourcePort.h"

#include <limits>

TextureSourcePort::TextureSourcePort()
{
    setName("Texture");
}

TextureSourcePort::~TextureSourcePort() {}

std::string TextureSourcePort::getClassName() const
{
    return "TextureSourcePort";
}

std::string TextureSourcePort::getType() const
{
    return "Texture";
}

size_t TextureSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender TextureSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t TextureSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t TextureSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool TextureSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 TextureSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
