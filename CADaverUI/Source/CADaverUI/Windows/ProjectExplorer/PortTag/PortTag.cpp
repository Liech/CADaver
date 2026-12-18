#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include "Database/Port/CadaverPorts.h"
#include "Execution/GatedDatabase.h"

#include <glm/glm.hpp>
#include <nlohmann/json.hpp>

PortTag::PortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
  : basePort(port)
  , gatedDatabase(gatedDatabase)
{
}

PortTag::~PortTag() {}

ImU32 PortTag::getColor() const
{
    return getColorFromRegistry(basePort->getType());
}

size_t PortTag::getConnections() const
{
    nlohmann::json res = gatedDatabase
                           .execute({
                             {    "type",     "GetPortConnectionCount" },
                             { "version",                            1 },
                             {    "port", basePort->getId().toString() }
    })
                           .toJson();
    return res.at("count").get<size_t>();
}

GatedDatabase& PortTag::getGatedDatabase() const
{
    return gatedDatabase;
}

ImU32 PortTag::getColorFromRegistry(const std::string& portType)
{
    static const CADacomb::SceneGraph::PortColorRegistry registry = CadaverPorts::createPortColorRegistry();
    glm::u8vec4                                          col      = registry.getColor(portType);
    return IM_COL32(col.r, col.g, col.b, col.a);
}
