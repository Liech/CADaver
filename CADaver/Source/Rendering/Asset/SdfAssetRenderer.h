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

namespace Polyglot
{
    class Node;
}

class Renderer;
class SdfAsset;

// Renders SdfAsset instances using GPU sphere-tracing via CADacomb::Render::SdfRaycastRenderer.
class SdfAssetRenderer : public AssetRenderer
{
  public:
    SdfAssetRenderer();
    virtual ~SdfAssetRenderer();

    virtual void setAsset(const CADacomb::GUID& assetId) override;
    virtual void render(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& sceneData) override;

  private:
    static void applyInputsFromNode(CADacomb::Sdf& targetSdf, const Polyglot::Node& node);

    CADacomb::GUID                                        assetId;
    glm::dmat4                                            uploadedWorldTransform = glm::dmat4(1.0);
    std::unique_ptr<CADacomb::Render::SdfRaycastRenderer> raycastRenderer;
    size_t                                                lastStateRevision     = std::numeric_limits<size_t>::max();
    bool                                                  cachedIsAttachedChild = false;
    CADacomb::AABB3                                       cachedBounds;
};
