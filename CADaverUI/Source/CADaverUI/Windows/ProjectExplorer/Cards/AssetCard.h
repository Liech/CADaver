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
class SceneGraphConnectionItem;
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

    void render(Windows&                                                         windows,
                const SceneGraphViewModel&                                       model,
                size_t                                                           nodeIndex,
                ImU32                                                            borderColor,
                const CADacomb::GUID&                                            disconnectLinkId,
                std::unordered_set<std::string>&                                 collapsedNodes,
                const std::function<void(const CADacomb::GUID&)>&                onRightClick,
                const std::function<void(size_t, ImU32, const CADacomb::GUID&)>& onRenderChildCard) const;

    virtual bool        renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const;
    virtual void        renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model) const;
    virtual void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const = 0;
    virtual std::string getIcon() const                                                     = 0;
    virtual bool        canHide() const;

  protected:
    virtual void   renderCustomBody() const;
    GatedDatabase& getGatedDatabase() const;

  private:
    void  renderCollapseButton(bool& isExpanded, std::unordered_set<std::string>& collapsedNodes) const;
    float renderTitle() const;
    void  handleTitleInteractions(Windows& windows, const std::function<void(const CADacomb::GUID&)>& onRightClick) const;
    void  handleDropOnNode(const CADacomb::GUID& draggedNodeId) const;
    void  renderUnlinkButton(const CADacomb::GUID& disconnectLinkId) const;
    void  renderPortTags(Windows& windows) const;
    void  renderSubtree(const std::vector<const SceneGraphConnectionItem*>&              attachConns,
                        const std::vector<const SceneGraphConnectionItem*>&              linkConns,
                        std::unordered_set<std::string>&                                 collapsedNodes,
                        const std::function<void(size_t, ImU32, const CADacomb::GUID&)>& onRenderChildCard) const;

    CADacomb::GUID         assetGuid;
    GatedDatabase&         gatedDatabase;
    static SvgIconRenderer iconRenderer;
};
