#include "VoxelAsset8BitRenderer.h"

#include "CADacomb/Geometry/Volume/SVO/SVO.h"
#include "CADacomb/Math/Interpolation/ColorTable.h"
#include "CADacombRender/SVORaycast/SVORaycastRenderer.h"
#include "CADacombRender/SVORaycast/TetraProxy/SVOTetraRaycastRenderer.h"
#include "CADaverClient/Workspace/Preferences/Preferences.h"
#include "CADaverClient/Workspace/Preferences/SVOPreferences.h"
#include "CADaverClient/Workspace/Selection.h"
#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include "Geometry/Voxel/Voxel8BitResource.h"
#include "Geometry/Voxel/VoxelSubObjectSelection.h"
#include "Region/BoxRegionAsset.h"
#include "Rendering/Renderer.h"
#include "Resources/ColorTable/ColorTableResource.h"
#include "Vulcant/Toolkit/SceneData.h"
#include "Workspace/Selection/SelectionEntry.h"

#include <cstdint>

VoxelAsset8BitRenderer::VoxelAsset8BitRenderer() {}

VoxelAsset8BitRenderer::~VoxelAsset8BitRenderer()
{
    raycastRenderer.reset();
    selectionRaycastRenderer.reset();
    tetraRaycastRenderer.reset();
}

void VoxelAsset8BitRenderer::setAsset(const CADacomb::GUID& newAssetId)
{
    assetId               = newAssetId;
    lastTransformStateRev = std::numeric_limits<size_t>::max();
    hasUploadedSvo        = false;
    dirty                 = true;
}

void VoxelAsset8BitRenderer::setRegion(const CADacomb::GUID& newRegionId)
{
    if (regionId == newRegionId)
    {
        return;
    }
    regionId              = newRegionId;
    lastRegionRevision    = 0;
    lastTransformStateRev = std::numeric_limits<size_t>::max();
    dirty                 = true;
}

void VoxelAsset8BitRenderer::updateSelectionRaycast(Renderer& renderer, const Selection& selection)
{
    size_t currentSelectionRevision = selection.getRevision();

    if (currentSelectionRevision == lastSelectionRevision && !dirty)
    {
        return;
    }

    lastSelectionRevision   = currentSelectionRevision;
    hasSelectionRaycastData = false;

    const SelectionEntry* entry = selection.findEntry(assetId, regionId);
    if (!entry)
    {
        return;
    }

    for (const auto& subObj : entry->getSubObjects())
    {
        auto voxelSub = std::dynamic_pointer_cast<const VoxelSubObjectSelection>(subObj);
        if (voxelSub && !voxelSub->isEmpty())
        {
            if (!selectionRaycastRenderer)
            {
                selectionRaycastRenderer = std::make_unique<CADacomb::Render::SVORaycastRenderer>(renderer.getDevice());
            }
            selectionRaycastRenderer->uploadSVO(voxelSub->getSVO());
            hasSelectionRaycastData = true;
            break;
        }
    }
}

void VoxelAsset8BitRenderer::syncColorTable(const ProjectReadView& readView, bool forceUpload)
{
    const ColorTableResource* colorTableRes = nullptr;
    if (std::shared_ptr<const Asset> linked = readView.getProject().getLinkedAsset(assetId, "ColorTable"))
    {
        const auto* candidateRes = dynamic_cast<const ColorTableResource*>(readView.tryGetAsset(linked->getId()));
        if (candidateRes && candidateRes->getVisible())
        {
            colorTableRes = candidateRes;
        }
    }

    bool           candidate = (colorTableRes != nullptr);
    CADacomb::GUID guid      = candidate ? colorTableRes->getId() : CADacomb::GUID();
    size_t         revision  = candidate ? colorTableRes->getRevision() : 0;

    if (!forceUpload && candidate == lastColorTableActive && guid == lastColorTableGuid && revision == lastColorTableRevision)
    {
        return;
    }

    lastColorTableGuid     = guid;
    lastColorTableRevision = revision;

    if (candidate && !colorTableRes->getColorTable().isEmpty())
    {
        lastColorTableActive = true;
        const auto& table    = colorTableRes->getColorTable();
        if (raycastRenderer)
        {
            raycastRenderer->setColorTable(table);
        }
        if (tetraRaycastRenderer)
        {
            tetraRaycastRenderer->setColorTable(table);
        }
        return;
    }

    lastColorTableActive = false;
    if (raycastRenderer)
    {
        raycastRenderer->clearColorTable();
    }
    if (tetraRaycastRenderer)
    {
        tetraRaycastRenderer->clearColorTable();
    }
}

void VoxelAsset8BitRenderer::render(Renderer& renderer, const ProjectReadView& readView, const Selection& selection, const Preferences& preferences, const Vulcant::Toolkit::SceneData& worldSceneData)
{
    if (assetId.isEmpty() || regionId.isEmpty())
    {
        return;
    }

    const bool lockedExclusive = readView.isLockedExclusive(assetId) || readView.isLockedExclusive(regionId);

    const SVOPreferences& svoPrefs = preferences.getSVOPreferences();

    int  renderMode      = lockedExclusive ? lastRenderMode : svoPrefs.getRenderMode();
    bool forceColorTable = false;
    if (!lockedExclusive && renderMode != lastRenderMode)
    {
        lastRenderMode  = renderMode;
        dirty           = true;
        forceColorTable = true;
        if (renderMode != 0)
        {
            raycastRenderer.reset();
            selectionRaycastRenderer.reset();
            hasSelectionRaycastData = false;
        }
        if (renderMode != 1)
        {
            tetraRaycastRenderer.reset();
        }
    }

    const glm::vec3 baseMeshColor(0.6f, 0.75f, 0.9f);
    uint32_t        maxDepth   = (svoPrefs.getMaxDepth() > 0) ? static_cast<uint32_t>(svoPrefs.getMaxDepth()) : 0u;
    lastMaxDepth               = maxDepth;
    lastPixelLodScale          = static_cast<float>(svoPrefs.getMinPixelSize());
    size_t currentTransformRev = readView.getTransformRevision();

    if (renderMode == 1)
    {
        if (!lockedExclusive && !tetraRaycastRenderer)
        {
            tetraRaycastRenderer = std::make_unique<CADacomb::Render::SVOTetraRaycastRenderer>(renderer.getDevice());
            wobbleStartTime      = std::chrono::steady_clock::now();
            dirty                = true;
            forceColorTable      = true;
        }

        if (!lockedExclusive)
        {
            const auto* voxelAsset = dynamic_cast<const Voxel8BitResource*>(readView.tryGetAsset(assetId));
            const auto* boxRegion  = dynamic_cast<const BoxRegionAsset*>(readView.tryGetAsset(regionId));
            if (voxelAsset && boxRegion)
            {
                bool needsUpload    = dirty || voxelAsset->getRevision() != lastRevision || boxRegion->getRevision() != lastRegionRevision || lastRebuildCounter != svoPrefs.getRebuildCounter();
                bool needsTransform = currentTransformRev != lastTransformStateRev;
                if (needsUpload || needsTransform)
                {
                    uploadedWorldTransform = boxRegion->getWorldTransform();
                    uploadedAABB           = boxRegion->getBounds();
                    lastTransformStateRev  = currentTransformRev;
                    hasUploadedSvo         = voxelAsset->hasSVO();
                    if (needsUpload)
                    {
                        if (hasUploadedSvo)
                        {
                            tetraRaycastRenderer->uploadSVO(voxelAsset->getSVO(), uploadedAABB, 4u);
                        }
                        dirty              = false;
                        lastRevision       = voxelAsset->getRevision();
                        lastRegionRevision = boxRegion->getRevision();
                        lastRebuildCounter = svoPrefs.getRebuildCounter();
                    }
                }
            }
        }

        if (!hasUploadedSvo || !tetraRaycastRenderer)
        {
            return;
        }

        if (!lockedExclusive)
        {
            syncColorTable(readView, forceColorTable);
        }

        float elapsedSeconds = std::chrono::duration<float>(std::chrono::steady_clock::now() - wobbleStartTime).count();
        tetraRaycastRenderer->deformSine(uploadedAABB, elapsedSeconds, 0.08f);
        tetraRaycastRenderer->render(renderer.getColor(),
                                     renderer.getNormal(),
                                     renderer.getDepth(),
                                     worldSceneData,
                                     uploadedAABB,
                                     uploadedWorldTransform,
                                     baseMeshColor,
                                     static_cast<float>(svoPrefs.getMinPixelSize()),
                                     maxDepth);
        return;
    }

    if (!lockedExclusive && !raycastRenderer)
    {
        raycastRenderer = std::make_unique<CADacomb::Render::SVORaycastRenderer>(renderer.getDevice());
        dirty           = true;
        forceColorTable = true;
    }

    if (!lockedExclusive)
    {
        updateSelectionRaycast(renderer, selection);

        const auto* voxelAsset = dynamic_cast<const Voxel8BitResource*>(readView.tryGetAsset(assetId));
        const auto* boxRegion  = dynamic_cast<const BoxRegionAsset*>(readView.tryGetAsset(regionId));
        if (voxelAsset && boxRegion)
        {
            bool needsUpload    = dirty || voxelAsset->getRevision() != lastRevision || boxRegion->getRevision() != lastRegionRevision || lastRebuildCounter != svoPrefs.getRebuildCounter();
            bool needsTransform = currentTransformRev != lastTransformStateRev;
            if (needsUpload || needsTransform)
            {
                uploadedWorldTransform = boxRegion->getWorldTransform();
                uploadedAABB           = boxRegion->getBounds();
                lastTransformStateRev  = currentTransformRev;
                hasUploadedSvo         = voxelAsset->hasSVO();
                if (needsUpload)
                {
                    if (hasUploadedSvo)
                    {
                        raycastRenderer->uploadSVO(voxelAsset->getSVO());
                    }
                    dirty              = false;
                    lastRevision       = voxelAsset->getRevision();
                    lastRegionRevision = boxRegion->getRevision();
                    lastRebuildCounter = svoPrefs.getRebuildCounter();
                }
            }
        }
    }

    if (!hasUploadedSvo || !raycastRenderer)
    {
        return;
    }

    if (!lockedExclusive)
    {
        syncColorTable(readView, forceColorTable);
    }

    if (hasSelectionRaycastData && selectionRaycastRenderer)
    {
        selectionRaycastRenderer->render(renderer.getColor(),
                                         renderer.getNormal(),
                                         renderer.getDepth(),
                                         worldSceneData,
                                         uploadedAABB,
                                         uploadedWorldTransform,
                                         glm::vec3(1.0f, 0.55f, 0.05f),
                                         static_cast<float>(svoPrefs.getMinPixelSize()),
                                         maxDepth);
    }

    raycastRenderer->render(
      renderer.getColor(), renderer.getNormal(), renderer.getDepth(), worldSceneData, uploadedAABB, uploadedWorldTransform, baseMeshColor, static_cast<float>(svoPrefs.getMinPixelSize()), maxDepth);
}

void VoxelAsset8BitRenderer::renderSelectionMask(Renderer&, Vulcant::VulcantImage& maskImage, const Vulcant::Toolkit::SceneData& sceneData)
{
    if (assetId.isEmpty() || regionId.isEmpty() || !hasUploadedSvo)
    {
        return;
    }

    if (lastRenderMode == 1 && tetraRaycastRenderer)
    {
        tetraRaycastRenderer->renderSelectionMask(maskImage, sceneData, uploadedAABB, uploadedWorldTransform, lastPixelLodScale, lastMaxDepth);
        return;
    }

    if (raycastRenderer)
    {
        raycastRenderer->renderSelectionMask(maskImage, sceneData, uploadedAABB, uploadedWorldTransform, lastPixelLodScale, lastMaxDepth);
    }
}
