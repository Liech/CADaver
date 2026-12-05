#pragma once

#include "CADacomb/Util/GUID.h"

#include <functional>
#include <imgui.h>
#include <unordered_set>

class GatedDatabase;
class PortTagRenderer;
class SceneGraphNodeItem;
class SceneGraphPortItem;
class SceneGraphViewModel;
class SvgIconRenderer;
class Windows;

// Base UI widget rendering a single SceneGraph asset card with icon, flow-layout port tags, and collapsible subtree.
class AssetCard
{
  public:
    AssetCard();
    virtual ~AssetCard();

    void render(GatedDatabase&                                                               gatedDatabase,
                Windows&                                                                     windows,
                const SceneGraphViewModel&                                                   model,
                size_t                                                                       nodeIndex,
                ImU32                                                                        borderColor,
                const CADacomb::GUID&                                                        disconnectLinkId,
                SvgIconRenderer&                                                             iconRenderer,
                const PortTagRenderer&                                                       portTagRenderer,
                std::unordered_set<std::string>&                                             collapsedNodes,
                const std::function<void(const CADacomb::GUID&)>&                            onRightClick,
                const std::function<void(const CADacomb::GUID&, const SceneGraphNodeItem&)>& onDropOnNode,
                const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnOutputPort,
                const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onDropOnInputPort,
                const std::function<void(const CADacomb::GUID&, const SceneGraphPortItem&)>& onClickOutputPort,
                const std::function<void(size_t, ImU32, const CADacomb::GUID&)>&             onRenderChildCard) const;

    virtual bool renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const;
    virtual void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphViewModel& model, const SceneGraphNodeItem& node) const;
    virtual void onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const;

  protected:
    virtual void renderCustomBody(GatedDatabase& gatedDatabase, const SceneGraphNodeItem& node) const;

  private:
    ImU32 findPortColor(const SceneGraphNodeItem& node, const CADacomb::GUID& portId) const;
};
