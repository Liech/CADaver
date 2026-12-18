#pragma once

#include "Vulcant/Toolkit/SceneData.h"

#include <memory>

namespace Vulcant
{
    class VulcantImage;
}

class Asset;
class GatedDatabase;
class ProjectSnapshot;
class Renderer;

// Abstract base class for rendering project assets into a Renderer.
class AssetRenderer
{
  public:
    AssetRenderer();
    virtual ~AssetRenderer();

    virtual void setAsset(const std::shared_ptr<const Asset>& asset);
    virtual void render(Renderer& renderer, GatedDatabase& gatedDatabase, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData) = 0;
    virtual void renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData);
};
