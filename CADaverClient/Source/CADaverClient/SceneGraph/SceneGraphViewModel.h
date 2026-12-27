#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADaverClient/SceneGraph/SceneGraphConnectionItem.h"

#include <cstddef>
#include <limits>
#include <string>
#include <unordered_map>
#include <vector>

class GatedDatabase;
class Project;
class ProjectReadView;
class ProjectSnapshot;

// Queries the SceneGraph via ProjectReadView and exposes node GUIDs and connections.
class SceneGraphViewModel
{
  public:
    SceneGraphViewModel();
    virtual ~SceneGraphViewModel();

    void refresh(GatedDatabase& gatedDatabase);
    void refresh(const ProjectSnapshot& snapshot);
    void refresh(const ProjectReadView& readView);

    const CADacomb::GUID&                        getRootNode() const;
    const std::vector<CADacomb::GUID>&           getNodes() const;
    const std::vector<SceneGraphConnectionItem>& getConnections() const;
    bool                                         hasNode(const CADacomb::GUID& nodeId) const;
    size_t                                       getNodeIndex(const CADacomb::GUID& nodeId) const;
    std::vector<size_t>                          getAttachedChildren(size_t parentNodeIndex) const;
    std::vector<size_t>                          getFreeRootIndices() const;
    CADacomb::GUID                               findParentAttachment(const CADacomb::GUID& childNodeId) const;

  private:
    CADacomb::GUID                          rootNode;
    std::vector<CADacomb::GUID>             nodes;
    std::vector<SceneGraphConnectionItem>   connections;
    std::unordered_map<std::string, size_t> nodeIndexByGuid;
    const GatedDatabase*                    lastDatabase         = nullptr;
    const ProjectSnapshot*                  lastSnapshot         = nullptr;
    const Project*                          lastProject          = nullptr;
    size_t                                  lastStateRevision    = std::numeric_limits<size_t>::max();
    size_t                                  lastTopologyRevision = std::numeric_limits<size_t>::max();
};
