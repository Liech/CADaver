#include "Windows/ProjectExplorer/PortTag/PortTag.h"

#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/CadaverPorts.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"

#include <glm/glm.hpp>

PortTag::PortTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
  : basePort(port)
  , gatedDatabase(gatedDatabase)
  , readView(readView)
{
}

PortTag::~PortTag() {}

ImU32 PortTag::getColor() const
{
    return getColorFromRegistry(basePort->getType());
}

size_t PortTag::getConnections() const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = readView.getProject().getSceneGraph().lock();
    if (!graph)
    {
        return 0;
    }

    CADacomb::GUID ownerId = graph->getPortOwner(basePort->getId());
    if (ownerId.isEmpty())
    {
        return 0;
    }

    return graph->getConnections(ownerId, basePort->getId()).size();
}

GatedDatabase& PortTag::getGatedDatabase() const
{
    return gatedDatabase;
}

const ProjectReadView& PortTag::getReadView() const
{
    return readView;
}

ImU32 PortTag::getColorFromRegistry(const std::string& portType)
{
    static const CADacomb::SceneGraph::PortColorRegistry registry = CadaverPorts::createPortColorRegistry();
    glm::u8vec4                                          col      = registry.getColor(portType);
    return IM_COL32(col.r, col.g, col.b, col.a);
}
