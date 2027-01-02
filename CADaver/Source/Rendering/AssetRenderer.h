#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Vulcant/Toolkit/SceneData.h"

namespace Vulcant
{
    class VulcantImage;
}

class Preferences;
class ProjectReadView;
class Renderer;
class Selection;

// Abstract base class for rendering project assets into a Renderer.
class AssetRenderer
{
  public:
    AssetRenderer();
    virtual ~AssetRenderer();

    virtual void setAsset(const CADacomb::GUID& assetId);
    virtual void setRegion(const CADacomb::GUID& regionId);
    virtual void render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData) = 0;
    virtual void renderSelectionMask(Renderer& renderer, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData);
    virtual void renderSubObjectHighlights(Renderer& renderer, const Vulcant::Toolkit::SceneData& sceneData);
};
