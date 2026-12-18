#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/ProjectExplorer/Cards/AssetCardFactory.h"

#include <cstddef>
#include <glm/glm.hpp>
#include <imgui.h>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class GatedDatabase;
class ProjectSnapshot;
class SceneGraphViewModel;
class Windows;

// Renders the SceneGraph forest (Scene hierarchy and Unattached nodes) using AssetCard widgets and flow-layout port tags.
class SceneTreeRenderer
{
  public:
    SceneTreeRenderer();
    virtual ~SceneTreeRenderer();

    void render(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model);
    void detachNode(GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot, const SceneGraphViewModel& model, const CADacomb::GUID& nodeId) const;

    const std::string& getFilter() const;
    void               setFilter(const std::string& filter);

  private:
    struct CardInstanceRect
    {
        ImVec2 min;
        ImVec2 max;
        bool   hovered = false;
    };

    void       pruneStaleCards(const SceneGraphViewModel& model);
    AssetCard& getOrCreateCard(GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot, const CADacomb::GUID& nodeId);
    void       renderNodeCard(GatedDatabase&              gatedDatabase,
                              Windows&                    windows,
                              const SceneGraphViewModel&  model,
                              size_t                      nodeIndex,
                              const CADacomb::GUID&       disconnectLinkId,
                              std::unordered_set<size_t>& activePath,
                              std::unordered_set<size_t>& renderedNodes);
    void       renderDuplicateIndicators() const;
    void       handleSceneHeaderDropTarget(GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot, const SceneGraphViewModel& model);
    void       handleDetachDropTarget(GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot, const SceneGraphViewModel& model);
    bool       matchesFilterRecursive(const ProjectSnapshot& snapshot, const SceneGraphViewModel& model, size_t nodeIndex, std::unordered_set<size_t>& visited) const;
    bool       matchesFilter(const ProjectSnapshot& snapshot, const CADacomb::GUID& nodeId) const;

    AssetCardFactory                                               cardFactory;
    std::unordered_map<std::string, std::unique_ptr<AssetCard>>    cards;
    std::unordered_map<std::string, std::string>                   cardAssetTypes;
    std::unordered_set<std::string>                                collapsedNodes;
    std::unordered_map<std::string, std::vector<CardInstanceRect>> renderedCardRects;
    std::string                                                    filter;
};
