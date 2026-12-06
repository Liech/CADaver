#pragma once

#include "CADacomb/Util/GUID.h"
#include "Windows/ProjectExplorer/PortContextMenu.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphViewModel.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneTreeRenderer.h"
#include "Windows/Window.h"

#include <string>

// Left-docked SceneGraph project explorer displaying the Scene hierarchy, unattached nodes, ports, and links.
class ProjectWindow : public Window
{
  public:
    ProjectWindow();
    virtual ~ProjectWindow();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        render() override;

    float getWidth() const;
    void  setWidth(float width);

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
    float               width           = 340.0f;
    bool                openRenamePopup = false;
};
