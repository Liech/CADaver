#pragma once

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

    SceneGraphViewModel viewModel;
    SceneTreeRenderer   treeRenderer;
    std::string         filterBuffer;
    float               width = 340.0f;
};
