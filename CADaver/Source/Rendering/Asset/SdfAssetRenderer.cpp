#include "Rendering/Asset/SdfAssetRenderer.h"

#include "CADacomb/Geometry/SDF/Sdf.h"
#include "CADacombRender/SDFRaycast/SdfRaycastRenderer.h"
#include "CADaverClient/Workspace/Preferences/Preferences.h"
#include "CADaverClient/Workspace/Preferences/SdfPreferences.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/SdfAsset.h"
#include "Rendering/AdaptiveSdfTarget.h"
#include "Rendering/Renderer.h"
#include "Resources/Material/MaterialResource.h"
#include "Vulcant/Toolkit/SceneData.h"

#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <iostream>
#include <string>

SdfAssetRenderer::SdfAssetRenderer() {}

SdfAssetRenderer::~SdfAssetRenderer() {}

void SdfAssetRenderer::setAsset(const CADacomb::GUID& assetIdInput)
{
    if (assetIdInput != assetId)
    {
        assetId           = assetIdInput;
        lastStateRevision = std::numeric_limits<size_t>::max();
    }
}

void SdfAssetRenderer::render(Renderer& renderer, const ProjectReadView& readView, const Selection&, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty())
    {
        return;
    }

    size_t currentRevision = readView.getStateRevision();
    if (currentRevision != lastStateRevision || !raycastRenderer)
    {
        const Asset*  asset = readView.tryGetAsset(assetId);
        CADacomb::Sdf resolvedSdf;
        bool          resolved = false;

        if (const auto* sdfAsset = dynamic_cast<const SdfAsset*>(asset))
        {
            resolvedSdf            = sdfAsset->resolveSdf(readView.getProject(), readView.getCurrentTime());
            uploadedWorldTransform = sdfAsset->getWorldTransform();
            resolved               = true;
        }
        else if (const auto* curveSdfAsset = dynamic_cast<const CurveSdfAsset*>(asset))
        {
            resolvedSdf            = curveSdfAsset->resolveSdf(readView.getProject(), readView.getCurrentTime());
            uploadedWorldTransform = curveSdfAsset->getWorldTransform();
            resolved               = true;
        }

        if (resolved)
        {
            cachedBounds = resolvedSdf.getAABB();

            if (!raycastRenderer)
            {
                raycastRenderer = std::make_unique<CADacomb::Render::SdfRaycastRenderer>(renderer.getDevice());
            }

            std::string error;
            if (!raycastRenderer->setSdf(resolvedSdf, error) && !error.empty())
            {
                std::cerr << "SdfAssetRenderer shader error: " << error << std::endl;
            }

            lastStateRevision = currentRevision;
        }
    }

    if (!raycastRenderer || !raycastRenderer->isReady())
    {
        return;
    }

    const SdfPreferences& sdfPrefs       = preferences.getSdfPreferences();
    AdaptiveSdfTarget&    adaptiveTarget = renderer.getAdaptiveSdfTarget();
    adaptiveTarget.markSdfRendered();

    glm::vec3 baseColor(0.75f, 0.78f, 0.82f);
    if (std::shared_ptr<const Asset> linkedMat = readView.getProject().getLinkedAsset(assetId, "Material"))
    {
        if (const auto* material = dynamic_cast<const MaterialResource*>(readView.tryGetAsset(linkedMat->getId())))
        {
            baseColor = material->getColor();
        }
    }

    uint32_t effectiveMaxSteps = std::max(16u, static_cast<uint32_t>(std::lround(static_cast<float>(sdfPrefs.getMaxSteps()) * adaptiveTarget.getStepScaleFactor())));
    float    effectiveHitEps   = static_cast<float>(sdfPrefs.getHitEpsilon()) * adaptiveTarget.getEpsilonFactor();

    if (adaptiveTarget.isLowResActive())
    {
        adaptiveTarget.prepareLowResPass();
        Vulcant::Toolkit::SceneData scaledScene = sceneData;
        glm::ivec2                  lowRes      = adaptiveTarget.getLowResolution();
        scaledScene.resolution                  = glm::vec2(static_cast<float>(lowRes.x), static_cast<float>(lowRes.y));

        raycastRenderer->render(adaptiveTarget.getLowColor(),
                                adaptiveTarget.getLowNormal(),
                                adaptiveTarget.getLowDepth(),
                                scaledScene,
                                cachedBounds,
                                uploadedWorldTransform,
                                baseColor,
                                effectiveMaxSteps,
                                effectiveHitEps,
                                static_cast<float>(sdfPrefs.getStepScale()),
                                static_cast<float>(sdfPrefs.getNormalEpsilon()),
                                static_cast<float>(sdfPrefs.getAmbientStrength()));
    }
    else
    {
        raycastRenderer->render(renderer.getColor(),
                                renderer.getNormal(),
                                renderer.getDepth(),
                                sceneData,
                                cachedBounds,
                                uploadedWorldTransform,
                                baseColor,
                                effectiveMaxSteps,
                                effectiveHitEps,
                                static_cast<float>(sdfPrefs.getStepScale()),
                                static_cast<float>(sdfPrefs.getNormalEpsilon()),
                                static_cast<float>(sdfPrefs.getAmbientStrength()));
    }
}
