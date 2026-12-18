#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Vulcant/Toolkit/SceneData.h"

namespace Vulcant
{
    class VulcantImage;
}

class AssetSnapshot;
class GatedDatabase;
class ProjectSnapshot;
class Renderer;

// Abstract base class for rendering project assets into a Renderer.
class AssetRenderer
{
  public:
    AssetRenderer();
    virtual ~AssetRenderer();

    virtual void setAsset(const CADacomb::GUID& assetId);
    virtual void render(Renderer& renderer, GatedDatabase& gatedDatabase, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData) = 0;
    virtual void renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData);
};
