#include "Rendering/Asset/SdfAssetRenderer.h"

#include "CADacomb/Geometry/SDF/Sdf.h"
#include "CADacombRender/SdfRaycastRenderer.h"
#include "CADaverClient/Workspace/Preferences/Preferences.h"
#include "CADaverClient/Workspace/Preferences/SdfPreferences.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Sdf/CurveSdfResource.h"
#include "Geometry/Sdf/SdfResource.h"
#include "Region/BoxRegionAsset.h"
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

void SdfAssetRenderer::setRegion(const CADacomb::GUID& regionIdInput)
{
    if (regionIdInput != regionId)
    {
        regionId          = regionIdInput;
        lastStateRevision = std::numeric_limits<size_t>::max();
    }
}

void SdfAssetRenderer::render(Renderer& renderer, const ProjectReadView& readView, const Selection&, const Preferences& preferences, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty() || regionId.isEmpty())
    {
        return;
    }

    size_t currentRevision = readView.getStateRevision();
    if (currentRevision != lastStateRevision || !raycastRenderer)
    {
        const Asset*          asset     = readView.tryGetAsset(assetId);
        const BoxRegionAsset* boxRegion = dynamic_cast<const BoxRegionAsset*>(readView.tryGetAsset(regionId));
        if (!asset || !boxRegion)
        {
            return;
        }

        CADacomb::Sdf resolvedSdf;
        bool          resolved = false;

        if (const auto* sdfResource = dynamic_cast<const SdfResource*>(asset))
        {
            resolvedSdf            = sdfResource->resolveSdf(readView.getProject(), readView.getCurrentTime(), regionId);
            uploadedWorldTransform = boxRegion->getWorldTransform();
            resolved               = true;
        }
        else if (const auto* curveSdfResource = dynamic_cast<const CurveSdfResource*>(asset))
        {
            resolvedSdf            = curveSdfResource->resolveSdf(readView.getProject(), readView.getCurrentTime(), regionId);
            uploadedWorldTransform = boxRegion->getWorldTransform();
            resolved               = true;
        }

        if (resolved)
        {
            cachedBounds = boxRegion->getBounds();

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
    lastMaxSteps               = effectiveMaxSteps;
    lastHitEpsilon             = effectiveHitEps;
    lastStepScale              = static_cast<float>(sdfPrefs.getStepScale());
    lastNormalEpsilon          = static_cast<float>(sdfPrefs.getNormalEpsilon());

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

void SdfAssetRenderer::renderSelectionMask(Renderer&, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty() || regionId.isEmpty() || !raycastRenderer || !raycastRenderer->isReady())
    {
        return;
    }

    raycastRenderer->renderSelectionMask(maskImage, sceneData, cachedBounds, uploadedWorldTransform, lastMaxSteps, lastHitEpsilon, lastStepScale, lastNormalEpsilon);
}
