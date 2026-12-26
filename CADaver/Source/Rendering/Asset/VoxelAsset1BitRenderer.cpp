#include "VoxelAsset1BitRenderer.h"

#include "CADacomb/Geometry/Volume/SVO/SVO.h"
#include "CADacombRender/SVORaycast/Renderer/SVORaycastRenderer.h"
#include "CADacombRender/SVORaycast/TetraProxy/SVOTetraRaycastRenderer.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "Core/BulkView/SelectionViewRAII.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "Vulcant/Toolkit/SceneData.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Geometry/Voxel/VoxelSubObjectSelection.h"
#include "Rendering/Renderer.h"
#include "Resources/Material/MaterialResource.h"
#include "Workspace/Preferences/SVOPreferences.h"
#include "Workspace/Selection/SelectionEntry.h"

#include <cstdint>

VoxelAsset1BitRenderer::VoxelAsset1BitRenderer() {}

VoxelAsset1BitRenderer::~VoxelAsset1BitRenderer()
{
    raycastRenderer.reset();
    selectionRaycastRenderer.reset();
    tetraRaycastRenderer.reset();
}

void VoxelAsset1BitRenderer::setAsset(const CADacomb::GUID& newAssetId)
{
    assetId               = newAssetId;
    lastTransformStateRev = std::numeric_limits<size_t>::max();
    hasUploadedSvo        = false;
    dirty                 = true;
}

void VoxelAsset1BitRenderer::updateSelectionRaycast(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot)
{
    size_t currentSelectionRevision = projectSnapshot.getSelectionRevision();

    if (currentSelectionRevision == lastSelectionRevision && !dirty)
    {
        return;
    }

    lastSelectionRevision   = currentSelectionRevision;
    hasSelectionRaycastData = false;

    std::unique_ptr<SelectionViewRAII> selectionView = assetSnapshot.getSelectionView();
    if (!selectionView)
    {
        return;
    }

    for (const auto& subObj : selectionView->get().getSubObjects())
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

void VoxelAsset1BitRenderer::render(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& worldSceneData)
{
    if (assetId.isEmpty())
    {
        return;
    }

    const SVOPreferences& svoPrefs = projectSnapshot.getPreferences().getSVOPreferences();

    int renderMode = svoPrefs.getRenderMode();
    if (renderMode != lastRenderMode)
    {
        lastRenderMode = renderMode;
        dirty          = true;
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

    glm::vec3 baseMeshColor(0.75f, 0.78f, 0.82f);
    if (std::optional<AssetSnapshot> materialSnap = projectSnapshot.findLinkedAsset(assetId, "Material"); materialSnap.has_value())
    {
        std::unique_ptr<BulkViewRAII> materialView = materialSnap->getBulkView();
        if (materialView && materialView->isType<MaterialResource>())
        {
            baseMeshColor = materialView->get<MaterialResource>().getColor();
        }
    }
    uint32_t        maxDepth        = (svoPrefs.getMaxDepth() > 0) ? static_cast<uint32_t>(svoPrefs.getMaxDepth()) : 0u;
    size_t          currentStateRev = projectSnapshot.getStateRevision();

    if (renderMode == 1)
    {
        if (!tetraRaycastRenderer)
        {
            tetraRaycastRenderer = std::make_unique<CADacomb::Render::SVOTetraRaycastRenderer>(renderer.getDevice());
            wobbleStartTime      = std::chrono::steady_clock::now();
            dirty                = true;
        }

        bool needsUpload    = dirty || assetSnapshot.getRevision() != lastRevision || lastRebuildCounter != svoPrefs.getRebuildCounter();
        bool needsTransform = currentStateRev != lastTransformStateRev;
        if (needsUpload || needsTransform)
        {
            std::unique_ptr<BulkViewRAII> view = assetSnapshot.getBulkView();
            if (!view || !view->isType<VoxelAsset1Bit>())
            {
                return;
            }
            const VoxelAsset1Bit& voxelAsset = view->get<VoxelAsset1Bit>();
            uploadedWorldTransform           = voxelAsset.getWorldTransform();
            uploadedAABB                     = voxelAsset.getAABB();
            lastTransformStateRev            = currentStateRev;
            hasUploadedSvo                   = voxelAsset.hasSVO();
            if (needsUpload)
            {
                if (hasUploadedSvo)
                {
                    tetraRaycastRenderer->uploadSVO(voxelAsset.getSVO(), uploadedAABB, 4u);
                }
                dirty              = false;
                lastRevision       = assetSnapshot.getRevision();
                lastRebuildCounter = svoPrefs.getRebuildCounter();
            }
        }

        if (!hasUploadedSvo)
        {
            return;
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

    if (!raycastRenderer)
    {
        raycastRenderer = std::make_unique<CADacomb::Render::SVORaycastRenderer>(renderer.getDevice());
        dirty           = true;
    }

    updateSelectionRaycast(renderer, assetSnapshot, projectSnapshot);

    bool needsUpload    = dirty || assetSnapshot.getRevision() != lastRevision || lastRebuildCounter != svoPrefs.getRebuildCounter();
    bool needsTransform = currentStateRev != lastTransformStateRev;
    if (needsUpload || needsTransform)
    {
        std::unique_ptr<BulkViewRAII> view = assetSnapshot.getBulkView();
        if (!view || !view->isType<VoxelAsset1Bit>())
        {
            return;
        }
        const VoxelAsset1Bit& voxelAsset = view->get<VoxelAsset1Bit>();
        uploadedWorldTransform           = voxelAsset.getWorldTransform();
        uploadedAABB                     = voxelAsset.getAABB();
        lastTransformStateRev            = currentStateRev;
        hasUploadedSvo                   = voxelAsset.hasSVO();
        if (needsUpload)
        {
            if (hasUploadedSvo)
            {
                raycastRenderer->uploadSVO(voxelAsset.getSVO());
            }
            dirty              = false;
            lastRevision       = assetSnapshot.getRevision();
            lastRebuildCounter = svoPrefs.getRebuildCounter();
        }
    }

    if (!hasUploadedSvo)
    {
        return;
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

    raycastRenderer->render(renderer.getColor(),
                            renderer.getNormal(),
                            renderer.getDepth(),
                            worldSceneData,
                            uploadedAABB,
                            uploadedWorldTransform,
                            baseMeshColor,
                            static_cast<float>(svoPrefs.getMinPixelSize()),
                            maxDepth);
}

void VoxelAsset1BitRenderer::renderSelectionMask(Renderer&, Vulcant::VulcantImage&, const Vulcant::Toolkit::SceneData&) {}
