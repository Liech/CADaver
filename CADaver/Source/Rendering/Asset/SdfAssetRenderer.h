#pragma once

#include "../AssetRenderer.h"
#include "CADacomb/Core/Util/AABB3.h"

#include <glm/glm.hpp>
#include <limits>
#include <memory>
#include <string>

namespace CADacomb
{
    class Sdf;

    namespace Render
    {
        class SdfRaycastRenderer;
    }
}

namespace Vulcant::Toolkit
{
    struct SceneData;
}

class Renderer;

// Renders SdfResource and CurveSdfResource instances within a host BoxRegionAsset using GPU sphere-tracing.
class SdfAssetRenderer final : public AssetRenderer
{
  public:
    SdfAssetRenderer();
    virtual ~SdfAssetRenderer();

    virtual void setAsset(const CADacomb::GUID& assetId) override;
    virtual void setRegion(const CADacomb::GUID& regionId) override;
    virtual void render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    CADacomb::GUID                                        assetId;
    CADacomb::GUID                                        regionId;
    glm::dmat4                                            uploadedWorldTransform = glm::dmat4(1.0);
    std::unique_ptr<CADacomb::Render::SdfRaycastRenderer> raycastRenderer;
    size_t                                                lastStateRevision = std::numeric_limits<size_t>::max();
    CADacomb::AABB3                                       cachedBounds;
};
