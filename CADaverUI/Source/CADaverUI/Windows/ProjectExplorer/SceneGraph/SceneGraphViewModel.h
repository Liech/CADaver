#pragma once

#include "CADacomb/Scene/SceneGraph/Port/PortColorRegistry.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "CADacomb/Util/GUID.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphConnectionItem.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"

#include <cstddef>
#include <limits>
#include <unordered_map>
#include <vector>

class GatedDatabase;

// Queries SceneGraph, Assets, and Selection via GatedDatabase and builds a UI-ready graph model.
class SceneGraphViewModel
{
  public:
    SceneGraphViewModel();
    virtual ~SceneGraphViewModel();

    void refresh(GatedDatabase& gatedDatabase);

    const CADacomb::GUID&                        getRootNode() const;
    const std::vector<SceneGraphNodeItem>&       getNodes() const;
    std::vector<SceneGraphNodeItem>&             getNodes();
    const std::vector<SceneGraphConnectionItem>& getConnections() const;
    bool                                         hasNode(const CADacomb::GUID& nodeId) const;
    size_t                                       getNodeIndex(const CADacomb::GUID& nodeId) const;
    std::vector<size_t>                          getAttachedChildren(size_t parentNodeIndex) const;
    std::vector<size_t>                          getFreeRootIndices() const;
    CADacomb::GUID                               findParentAttachment(const CADacomb::GUID& childNodeId) const;

  private:
    static ImU32 toImU32(const glm::u8vec4& color);

    CADacomb::SceneGraph::PortFactory       portFactory;
    CADacomb::SceneGraph::PortColorRegistry portColors;
    CADacomb::GUID                          rootNode;
    std::vector<SceneGraphNodeItem>         nodes;
    std::vector<SceneGraphConnectionItem>   connections;
    std::unordered_map<std::string, size_t> nodeIndexByGuid;
    const GatedDatabase*                    lastDatabase      = nullptr;
    size_t                                  lastStateRevision = std::numeric_limits<size_t>::max();
};
