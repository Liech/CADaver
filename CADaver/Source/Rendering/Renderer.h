#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Vulcant/Interface/Graphic/VulcantCullMode.h"
#include "Vulcant/Toolkit/Renderer/MeshRenderer.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <glm/glm.hpp>
#include <map>
#include <memory>
#include <vector>

class Asset;
class AssetRenderer;
class CadExtrudePreviewRenderer;
class CadExtrudePreviewState;
class GatedDatabase;
class Project;
class ProjectSnapshot;
class Selection;
class SelectionOutlineRenderer;

namespace Vulcant
{
    class VulcantDevice;
    class VulcantGraphicCommand;
    class VulcantImage;
    class VulcantUi;
    class VulcantWindow;
}

// Coordinates rendering pipelines, offscreen target images, scene data, and ImGui UI rendering.
class Renderer
{
  public:
    Renderer(Vulcant::VulcantDevice& device, Vulcant::VulcantWindow& window, const glm::ivec2& resolution, GatedDatabase& gatedDatabase);
    virtual ~Renderer();

    void setResolution(const glm::ivec2& resolution);

    void render(const Vulcant::Toolkit::SceneData& sceneData, const ProjectSnapshot& projectSnapshot);
    void beginUiFrame();

    Vulcant::VulcantDevice&  getDevice() const;
    Vulcant::VulcantImage&   getColor() const;
    Vulcant::VulcantImage&   getDepth() const;
    Vulcant::VulcantImage&   getNormal() const;
    Vulcant::VulcantImage&   getResult() const;
    const Project&          getProject() const;
    const Selection&        getSelection() const;
    CadExtrudePreviewState& getCadExtrudePreviewState();

  private:
    void clear(const ProjectSnapshot& projectSnapshot);
    void renderAsset(const std::shared_ptr<const Asset>& asset, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData);
    void renderSelectionOutlines(const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData);
    void pruneRenderers(const std::vector<std::shared_ptr<const Asset>>& activeAssets);
    void renderUi();
    void recordClearPass(const ProjectSnapshot& projectSnapshot);
    void recordUiCommand();

    Vulcant::VulcantDevice&                                  device;
    Vulcant::VulcantWindow&                                  window;
    glm::ivec2                                               resolution;
    GatedDatabase&                                           gatedDatabase;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>          drawCmd;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>          uiCmdG;
    std::unique_ptr<Vulcant::VulcantUi>                      ui;
    std::unique_ptr<Vulcant::VulcantImage>                   colorImage;
    std::unique_ptr<Vulcant::VulcantImage>                   depthImage;
    std::unique_ptr<Vulcant::VulcantImage>                   normalImage;
    std::unique_ptr<Vulcant::Toolkit::MeshRenderer>          clearRenderer;
    std::unique_ptr<SelectionOutlineRenderer>                selectionOutlineRenderer;
    std::unique_ptr<CadExtrudePreviewState>                  cadExtrudePreviewState;
    std::unique_ptr<CadExtrudePreviewRenderer>               cadExtrudePreviewRenderer;
    std::map<CADacomb::GUID, std::shared_ptr<AssetRenderer>> renderers;
    std::map<CADacomb::GUID, std::weak_ptr<const Asset>>     rendererAssets;
};
