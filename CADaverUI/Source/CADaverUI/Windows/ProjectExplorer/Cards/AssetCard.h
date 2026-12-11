#pragma once

#include "CADacomb/Util/GUID.h"
#include "Windows/ProjectExplorer/SvgIconRenderer.h"

#include <functional>
#include <imgui.h>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

class GatedDatabase;
class PortTag;
class SceneGraphNodeItem;
class SceneGraphPortItem;
class SceneGraphViewModel;
class Windows;

// Base UI widget rendering a single SceneGraph asset card with icon, flow-layout port tags, and collapsible subtree.
class AssetCard
{
  public:
    AssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~AssetCard();

    const CADacomb::GUID&                 getId() const;
    std::string                           getName() const;
    std::vector<std::unique_ptr<PortTag>> getPortTags() const;

    void render(GatedDatabase&                                                               gatedDatabase,
                Windows&                                                                     windows,
                const SceneGraphViewModel&                                                   model,
                size_t                                                                       nodeIndex,
                ImU32                                                                        borderColor,
                const CADacomb::GUID&                                                        disconnectLinkId,
                SvgIconRenderer&                                                             iconRenderer,
                std::unordered_set<std::string>&                                             collapsedNodes,
                const std::function<void(const CADacomb::GUID&)>&                            onRightClick,
                const std::function<void(const CADacomb::GUID&, const SceneGraphNodeItem&)>& onDropOnNode,
                const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClickOutputPort,
                const std::function<void(size_t, ImU32, const CADacomb::GUID&)>&             onRenderChildCard) const;

    virtual bool        renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const;
    virtual void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const;
    virtual void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const = 0;
    virtual std::string getIcon() const                                                                                     = 0;
    virtual bool        canHide() const;

  protected:
    virtual void   renderCustomBody(GatedDatabase& gatedDatabase, const SceneGraphNodeItem& node) const;
    GatedDatabase& getGatedDatabase() const;

  private:
    float  renderTitle() const;
    size_t countPortConnections(const SceneGraphViewModel& model, const SceneGraphNodeItem& node, const SceneGraphPortItem& port, bool isOutput) const;
    void   renderPortList(GatedDatabase&                                                               gatedDatabase,
                          const SceneGraphViewModel&                                                   model,
                          const SceneGraphNodeItem&                                                    node,
                          const std::vector<SceneGraphPortItem>&                                       ports,
                          bool                                                                         isOutput,
                          float                                                                        startX,
                          float                                                                        maxWidth,
                          float&                                                                       currentX,
                          bool&                                                                        hasAnyPill,
                          const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClick) const;

    CADacomb::GUID         assetGuid;
    GatedDatabase&         gatedDatabase;
    static SvgIconRenderer titleIconRenderer;
};
