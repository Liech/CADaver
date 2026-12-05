#pragma once

#include "CADacomb/Util/GUID.h"
#include "Windows/ProjectExplorer/PortContextMenu.h"
#include "Windows/ProjectExplorer/SceneGraphViewModel.h"
#include "Windows/ProjectExplorer/SceneTreeRenderer.h"
#include "Windows/Window.h"

#include <string>

// Classic tree-view SceneGraph explorer displaying Root hierarchy, free nodes, ports, and links.
class ProjectWindowNew : public Window
{
  public:
    ProjectWindowNew();
    virtual ~ProjectWindowNew();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        render() override;

  private:
    void renderToolbar();
    void renderContextMenu();
    void renderPortContextMenu();
    void renderRenamePopup();

    SceneGraphViewModel viewModel;
    SceneTreeRenderer   treeRenderer;
    PortContextMenu     portContextMenu;
    CADacomb::GUID      contextNode;
    CADacomb::GUID      contextPortNode;
    std::string         contextPortType;
    std::string         filterBuffer;
    std::string         renameBuffer;
    bool                openRenamePopup = false;
};
