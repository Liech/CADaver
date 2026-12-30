#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <glm/glm.hpp>
#include <vector>

namespace CADacomb::SceneGraph
{
    class SceneGraph;
}

class Asset;
class Project;

// Resolves spatial region contexts, linked content resources, and effective world frames across the SceneGraph.
class RegionContentResolver final
{
  public:
    RegionContentResolver();
    virtual ~RegionContentResolver();

    static std::vector<CADacomb::GUID> getLinkedContentIds(const CADacomb::SceneGraph::SceneGraph& graph, const Asset& regionAsset);
    static std::vector<CADacomb::GUID> getHostRegionIds(const Project& project, const CADacomb::GUID& contentId);
    static glm::dmat4                  resolveContentWorldFrame(const Project& project, const CADacomb::GUID& contentId, const CADacomb::GUID& contextRegionId);
};
