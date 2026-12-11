#pragma once

#include "CADacomb/Util/GUID.h"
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
class SceneGraphViewModel;
class Windows;

// Renders the SceneGraph forest (Scene hierarchy and Unattached nodes) using AssetCard widgets and flow-layout port tags.
class SceneTreeRenderer
{
  public:
    SceneTreeRenderer();
    virtual ~SceneTreeRenderer();

    void render(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model);
    void detachNode(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, const CADacomb::GUID& nodeId) const;

    const std::string& getFilter() const;
    void               setFilter(const std::string& filter);

  private:
    void       pruneStaleCards(const SceneGraphViewModel& model);
    AssetCard& getOrCreateCard(GatedDatabase& gatedDatabase, const CADacomb::GUID& nodeId);
    void       renderNodeCard(GatedDatabase&              gatedDatabase,
                              Windows&                    windows,
                              const SceneGraphViewModel&  model,
                              size_t                      nodeIndex,
                              const CADacomb::GUID&       disconnectLinkId,
                              std::unordered_set<size_t>& activePath);
    void       handleSceneHeaderDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model);
    void       handleDetachDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model);
    bool       matchesFilterRecursive(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, size_t nodeIndex, std::unordered_set<size_t>& visited) const;
    bool       matchesFilter(GatedDatabase& gatedDatabase, const CADacomb::GUID& nodeId) const;

    AssetCardFactory                                            cardFactory;
    std::unordered_map<std::string, std::unique_ptr<AssetCard>> cards;
    std::unordered_map<std::string, std::string>                cardAssetTypes;
    std::unordered_set<std::string>                             collapsedNodes;
    std::string                                                 filter;
};
