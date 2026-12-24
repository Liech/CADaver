#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include "Polyglot/Node.h"

#include <imgui.h>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace CADacomb::SceneGraph
{
    class Port;
}

class GatedDatabase;
class PortTag;
class ProjectSnapshot;
class Windows;

// Base UI widget rendering a single SceneGraph asset card with icon and flow-layout port tags.
class AssetCard
{
  public:
    AssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~AssetCard();

    const CADacomb::GUID&                 getId() const;
    std::string                           getName() const;
    std::vector<std::unique_ptr<PortTag>> getPortTags() const;

    void render(Windows& windows);

    virtual bool renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const;
    virtual void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const;
    virtual bool canHide() const;

  protected:
    virtual void           onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const = 0;
    virtual std::string    getIcon() const                                                     = 0;
    virtual void           renderCustomBody();
    // Appends live, asset-specific rows to the icon tooltip; receives the asset's detail data (only called when details are available).
    virtual void           renderTooltipDetailRows(const Polyglot::Node& details) const;
    GatedDatabase&         getGatedDatabase() const;
    const ProjectSnapshot& getSnapshot() const;

  private:
    void  refreshCachedPorts();
    float renderTitle();
    bool  handleCardInteractions() const;
    void  handleDropOnNode(const CADacomb::GUID& draggedNodeId) const;
    void  handlePortDropOnNode(const CADacomb::GUID& draggedNodeId, const CADacomb::GUID& draggedPortId) const;
    bool  renderMaleAttachPorts() const;
    void  renderPortTags(Windows& windows) const;
    void  renderCardContextMenu(Windows& windows);
    void  renderTooltip() const;
    void  renderTooltipDetails() const;

    CADacomb::GUID                                           assetGuid;
    GatedDatabase&                                           gatedDatabase;
    const ProjectSnapshot&                                   snapshot;
    bool                                                     isRenaming       = false;
    bool                                                     focusRenameInput = false;
    std::string                                              renameBuffer;
    size_t                                                   lastPortsRevision = std::numeric_limits<size_t>::max();
    std::vector<std::shared_ptr<CADacomb::SceneGraph::Port>> cachedPorts;
};
