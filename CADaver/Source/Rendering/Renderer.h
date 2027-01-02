#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <glm/glm.hpp>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Vulcant::Toolkit
{
    class MeshRenderer;
    struct SceneData;
}

class AdaptiveSdfTarget;
class AssetRenderer;
class CadExtrudePreviewRenderer;
class CadExtrudePreviewState;
class Preferences;
class ProjectReadView;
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
class Renderer final
{
  public:
    Renderer(Vulcant::VulcantDevice& device, Vulcant::VulcantWindow& window, const glm::ivec2& resolution);
    virtual ~Renderer();

    void setResolution(const glm::ivec2& resolution);

    void render(const Vulcant::Toolkit::SceneData& sceneData, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences);
    void beginUiFrame();

    Vulcant::VulcantDevice& getDevice() const;
    Vulcant::VulcantImage&  getColor() const;
    Vulcant::VulcantImage&  getDepth() const;
    Vulcant::VulcantImage&  getNormal() const;
    Vulcant::VulcantImage&  getResult() const;
    AdaptiveSdfTarget&      getAdaptiveSdfTarget();
    CadExtrudePreviewState& getCadExtrudePreviewState();

  private:
    void clear(const Preferences& preferences);
    void renderAsset(const CADacomb::GUID&              regionId,
                     const CADacomb::GUID&              assetId,
                     const std::string&                 assetType,
                     const ProjectReadView&             readView,
                     const Selection&                   selection,
                     const Preferences&                 preferences,
                     const Vulcant::Toolkit::SceneData& sceneData);
    void renderSelectionOutlines(const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData);
    void pruneRenderers(const ProjectReadView& readView);
    void renderUi();
    void recordClearPass(const Preferences& preferences);
    void recordUiCommand();

    Vulcant::VulcantDevice&                                                             device;
    Vulcant::VulcantWindow&                                                             window;
    glm::ivec2                                                                          resolution;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>                                     drawCmd;
    std::unique_ptr<Vulcant::VulcantGraphicCommand>                                     uiCmdG;
    std::unique_ptr<Vulcant::VulcantUi>                                                 ui;
    std::unique_ptr<Vulcant::VulcantImage>                                              colorImage;
    std::unique_ptr<Vulcant::VulcantImage>                                              depthImage;
    std::unique_ptr<Vulcant::VulcantImage>                                              normalImage;
    std::unique_ptr<Vulcant::Toolkit::MeshRenderer>                                     clearRenderer;
    std::unique_ptr<SelectionOutlineRenderer>                                           selectionOutlineRenderer;
    std::unique_ptr<AdaptiveSdfTarget>                                                  adaptiveSdfTarget;
    std::unique_ptr<CadExtrudePreviewState>                                             cadExtrudePreviewState;
    std::unique_ptr<CadExtrudePreviewRenderer>                                          cadExtrudePreviewRenderer;
    std::map<std::pair<CADacomb::GUID, CADacomb::GUID>, std::shared_ptr<AssetRenderer>> renderers;
    std::map<std::pair<CADacomb::GUID, CADacomb::GUID>, std::string>                    rendererTypes;
};
