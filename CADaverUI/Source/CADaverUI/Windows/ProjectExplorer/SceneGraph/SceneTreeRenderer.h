#pragma once

#include "CADacomb/Util/GUID.h"
#include "Windows/ProjectExplorer/AssetCardFactory.h"
#include "Windows/ProjectExplorer/PortTagRenderer.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <cstddef>
#include <imgui.h>
#include <string>
#include <unordered_set>
#include <vector>

class GatedDatabase;
class SceneGraphNodeItem;
class SceneGraphPortItem;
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
    bool               consumeRightClickNode(CADacomb::GUID& outNodeId);
    bool               consumePortClick(CADacomb::GUID& outNodeId, std::string& outPortType);
    AssetCardFactory&  getCardFactory();

  private:
    void                renderNodeCard(GatedDatabase&              gatedDatabase,
                                       Windows&                    windows,
                                       const SceneGraphViewModel&  model,
                                       size_t                      nodeIndex,
                                       ImU32                       borderColor,
                                       const CADacomb::GUID&       disconnectLinkId,
                                       std::unordered_set<size_t>& activePath);
    void                handleSceneHeaderDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model);
    void                handleDetachDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model);
    void                handleDropOnNode(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, const CADacomb::GUID& draggedNodeId, const SceneGraphNodeItem& targetNode);
    void                connectDraggedToOutputPort(GatedDatabase&             gatedDatabase,
                                                   const SceneGraphViewModel& model,
                                                   const CADacomb::GUID&      draggedNodeId,
                                                   const SceneGraphNodeItem&  targetNode,
                                                   const SceneGraphPortItem&  targetPort);
    void                connectDraggedToInputPort(GatedDatabase&             gatedDatabase,
                                                  const SceneGraphViewModel& model,
                                                  const CADacomb::GUID&      draggedNodeId,
                                                  const SceneGraphNodeItem&  targetNode,
                                                  const SceneGraphPortItem&  targetPort);
    bool                matchesFilterRecursive(const SceneGraphViewModel& model, size_t nodeIndex, std::unordered_set<size_t>& visited) const;
    bool                matchesFilter(const SceneGraphNodeItem& node) const;
    bool                isAncestor(const SceneGraphViewModel& model, const CADacomb::GUID& potentialAncestorId, const CADacomb::GUID& nodeId) const;
    bool                isMatrixPort(const SceneGraphPortItem& port) const;
    std::vector<double> computePreservedParentParameters(GatedDatabase&            gatedDatabase,
                                                         const CADacomb::GUID&     parentNodeId,
                                                         const CADacomb::GUID&     childNodeId,
                                                         const SceneGraphPortItem& parentPort) const;

    SvgIconRenderer                 iconRenderer;
    PortTagRenderer                 portTagRenderer;
    AssetCardFactory                cardFactory;
    std::unordered_set<std::string> collapsedNodes;
    std::string                     filter;
    CADacomb::GUID                  rightClickNode;
    bool                            hasRightClick = false;
    CADacomb::GUID                  clickedPortNode;
    std::string                     clickedPortType;
    bool                            hasPortClick = false;
};
