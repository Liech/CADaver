#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include "Core/Database/CadaverPorts.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include <glm/glm.hpp>

PortTag::PortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : basePort(port)
  , gatedDatabase(gatedDatabase)
  , snapshot(snapshot)
{
}

PortTag::~PortTag() {}

ImU32 PortTag::getColor() const
{
    return getColorFromRegistry(basePort->getType());
}

size_t PortTag::getConnections() const
{
    return snapshot.countPortConnections(basePort->getId());
}

GatedDatabase& PortTag::getGatedDatabase() const
{
    return gatedDatabase;
}

const ProjectSnapshot& PortTag::getSnapshot() const
{
    return snapshot;
}

ImU32 PortTag::getColorFromRegistry(const std::string& portType)
{
    static const CADacomb::SceneGraph::PortColorRegistry registry = CadaverPorts::createPortColorRegistry();
    glm::u8vec4                                          col      = registry.getColor(portType);
    return IM_COL32(col.r, col.g, col.b, col.a);
}
