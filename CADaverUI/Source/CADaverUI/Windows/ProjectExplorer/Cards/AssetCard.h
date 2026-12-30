#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Polyglot/Node.h"

#include <imgui.h>
#include <memory>
#include <string>
#include <vector>

class GatedDatabase;
class PortTag;
class ProjectReadView;
class Windows;

// Base UI widget rendering a single SceneGraph asset card with icon and flow-layout port tags.
class AssetCard
{
  public:
    AssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase);
    virtual ~AssetCard();

    const CADacomb::GUID&                 getId() const;
    const CADacomb::GUID&                 getContextRegion() const;
    void                                  setContextRegion(const CADacomb::GUID& newContextRegionGuid);
    std::string                           getName(const ProjectReadView& readView) const;
    std::vector<std::unique_ptr<PortTag>> getPortTags(const ProjectReadView& readView) const;

    void render(const ProjectReadView& readView, Windows& windows);

    virtual bool renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const;
    virtual void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const;
    virtual bool canHide() const;

  protected:
    virtual void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const = 0;
    virtual std::string getIcon() const                                                     = 0;
    virtual void        renderCustomBody(const ProjectReadView& readView);
    virtual void        renderTooltipDetailRows(const ProjectReadView& readView) const;
    GatedDatabase&      getGatedDatabase() const;
    void                enqueueCardCommand(const Polyglot::Node& command) const;

  private:
    float renderTitle(const ProjectReadView& readView, Windows& windows);
    bool  handleCardInteractions(const ProjectReadView& readView, Windows& windows) const;
    void  handleDropOnNode(const ProjectReadView& readView, Windows& windows, const CADacomb::GUID& draggedNodeId) const;
    void  handlePortDropOnNode(const ProjectReadView& readView, Windows& windows, const CADacomb::GUID& draggedNodeId, const CADacomb::GUID& draggedPortId) const;
    bool  renderMaleAttachPorts(const ProjectReadView& readView) const;
    void  renderPortTags(const ProjectReadView& readView, Windows& windows) const;
    void  renderCardContextMenu(const ProjectReadView& readView, Windows& windows);
    void  renderTooltip(const ProjectReadView& readView, Windows& windows) const;

    CADacomb::GUID assetGuid;
    CADacomb::GUID contextRegionGuid;
    GatedDatabase& gatedDatabase;
    Windows*       activeWindows    = nullptr;
    bool           isRenaming       = false;
    bool           focusRenameInput = false;
    std::string    renameBuffer;
};
