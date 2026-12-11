#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include "Database/Port/CadaverPorts.h"

PortTag::PortTag() {}

PortTag::~PortTag() {}

ImU32 PortTag::getColor() const
{
    return getColorFromRegistry("");
}

ImU32 PortTag::getColorFromRegistry(const std::string& portType)
{
    static const CADacomb::SceneGraph::PortColorRegistry registry = CadaverPorts::createPortColorRegistry();
    glm::u8vec4                                          col      = registry.getColor(portType);
    return IM_COL32(col.r, col.g, col.b, col.a);
}
