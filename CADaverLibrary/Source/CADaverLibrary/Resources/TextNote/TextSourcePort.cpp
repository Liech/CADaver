#include "Resources/TextNote/TextSourcePort.h"

#include <limits>

TextSourcePort::TextSourcePort()
{
    setName("Text");
}

TextSourcePort::~TextSourcePort() {}

std::string TextSourcePort::getClassName() const
{
    return "TextSourcePort";
}

std::string TextSourcePort::getType() const
{
    return "Text";
}

size_t TextSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender TextSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t TextSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t TextSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool TextSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 TextSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
