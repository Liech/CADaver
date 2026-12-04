#pragma once

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Util/GUID.h"

#include <cstddef>
#include <imgui.h>
#include <string>
#include <unordered_set>

class GatedDatabase;
class SceneGraphNodeItem;
class SceneGraphPortItem;
class SceneGraphViewModel;

// Renders the SceneGraph forest (Root hierarchy and Unattached free nodes) as a classic ImGui tree view.
class SceneTreeRenderer
{
  public:
    SceneTreeRenderer();
    virtual ~SceneTreeRenderer();

    void render(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model);

    bool                                 getShowPorts() const;
    void                                 setShowPorts(bool showPorts);
    CADacomb::SceneGraph::ConnectionMode getConnectMode() const;
    void                                 setConnectMode(CADacomb::SceneGraph::ConnectionMode connectMode);
    const std::string&                   getFilter() const;
    void                                 setFilter(const std::string& filter);
    bool                                 consumeRightClickNode(CADacomb::GUID& outNodeId);

  private:
    void renderNodeSubtree(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, size_t nodeIndex, std::unordered_set<size_t>& visited);
    void renderNodePorts(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, size_t nodeIndex, std::unordered_set<size_t>& visited);
    bool renderVisibilityButton(const std::string& buttonId, bool isVisible);
    void drawPortDot(ImU32 color, bool filled);
    void handleNodeDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode);
    void handleOutputPortDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const SceneGraphPortItem& targetPort);
    void handleInputPortDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model, const SceneGraphNodeItem& targetNode, const SceneGraphPortItem& targetPort);
    void handleDetachDropTarget(GatedDatabase& gatedDatabase, const SceneGraphViewModel& model);
    void connectDraggedToOutputPort(GatedDatabase&             gatedDatabase,
                                    const SceneGraphViewModel& model,
                                    const CADacomb::GUID&      draggedNodeId,
                                    const SceneGraphNodeItem&  targetNode,
                                    const SceneGraphPortItem&  targetPort);
    void connectDraggedToInputPort(GatedDatabase&             gatedDatabase,
                                   const SceneGraphViewModel& model,
                                   const CADacomb::GUID&      draggedNodeId,
                                   const SceneGraphNodeItem&  targetNode,
                                   const SceneGraphPortItem&  targetPort);
    bool matchesFilterRecursive(const SceneGraphViewModel& model, size_t nodeIndex, std::unordered_set<size_t>& visited) const;
    bool matchesFilter(const SceneGraphNodeItem& node) const;
    bool isAncestor(const SceneGraphViewModel& model, const CADacomb::GUID& potentialAncestorId, const CADacomb::GUID& nodeId) const;

    bool                                 showPorts   = false;
    CADacomb::SceneGraph::ConnectionMode connectMode = CADacomb::SceneGraph::ConnectionMode::Attach;
    std::string                          filter;
    CADacomb::GUID                       rightClickNode;
    bool                                 hasRightClick = false;
};
