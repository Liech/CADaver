#include "VoxelAsset8BitRenderer.h"

#include "CADacomb/Geometry/Volume/SVO/SVO.h"
#include "CADacomb/Math/Interpolation/ColorTable.h"
#include "CADacombRender/SVORaycast/Renderer/SVORaycastRenderer.h"
#include "CADacombRender/SVORaycast/TetraProxy/SVOTetraRaycastRenderer.h"
#include "Core/BulkView/BulkViewRAII.h"
#include "Core/BulkView/SelectionViewRAII.h"
#include "CADaverClient/Snapshot/AssetSnapshot.h"
#include "Vulcant/Toolkit/SceneData.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"
#include "Geometry/Voxel/VoxelSubObjectSelection.h"
#include "Rendering/Renderer.h"
#include "Resources/ColorTable/ColorTableResource.h"
#include "Workspace/Preferences/SVOPreferences.h"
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

void VoxelAsset8BitRenderer::updateSelectionRaycast(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot)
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

void VoxelAsset8BitRenderer::syncColorTable(const ProjectSnapshot& projectSnapshot, bool forceUpload)
{
    std::optional<AssetSnapshot> linkedSnap = projectSnapshot.findLinkedAsset(assetId, "ColorTable");
    bool                         candidate  = linkedSnap.has_value() && linkedSnap->isVisible();
    CADacomb::GUID               guid       = candidate ? linkedSnap->getId() : CADacomb::GUID();
    size_t                       revision   = candidate ? linkedSnap->getRevision() : 0;

    if (!forceUpload && candidate == lastColorTableActive && guid == lastColorTableGuid && revision == lastColorTableRevision)
    {
        return;
    }

    lastColorTableGuid     = guid;
    lastColorTableRevision = revision;

    if (candidate)
    {
        std::unique_ptr<BulkViewRAII> colorView = linkedSnap->getBulkView();
        if (colorView && colorView->isType<ColorTableResource>() && !colorView->get<ColorTableResource>().getColorTable().isEmpty())
        {
            lastColorTableActive = true;
            const auto& table    = colorView->get<ColorTableResource>().getColorTable();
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

void VoxelAsset8BitRenderer::render(Renderer& renderer, const AssetSnapshot& assetSnapshot, const ProjectSnapshot& projectSnapshot, const Vulcant::Toolkit::SceneData& worldSceneData)
{
    if (assetId.isEmpty())
    {
        return;
    }

    const SVOPreferences& svoPrefs = projectSnapshot.getPreferences().getSVOPreferences();

    int  renderMode      = svoPrefs.getRenderMode();
    bool forceColorTable = false;
    if (renderMode != lastRenderMode)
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
    uint32_t        maxDepth        = (svoPrefs.getMaxDepth() > 0) ? static_cast<uint32_t>(svoPrefs.getMaxDepth()) : 0u;
    size_t          currentStateRev = projectSnapshot.getStateRevision();

    if (renderMode == 1)
    {
        if (!tetraRaycastRenderer)
        {
            tetraRaycastRenderer = std::make_unique<CADacomb::Render::SVOTetraRaycastRenderer>(renderer.getDevice());
            wobbleStartTime      = std::chrono::steady_clock::now();
            dirty                = true;
            forceColorTable      = true;
        }

        bool needsUpload    = dirty || assetSnapshot.getRevision() != lastRevision || lastRebuildCounter != svoPrefs.getRebuildCounter();
        bool needsTransform = currentStateRev != lastTransformStateRev;
        if (needsUpload || needsTransform)
        {
            std::unique_ptr<BulkViewRAII> view = assetSnapshot.getBulkView();
            if (!view || !view->isType<VoxelAsset8Bit>())
            {
                return;
            }
            const VoxelAsset8Bit& voxelAsset = view->get<VoxelAsset8Bit>();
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

        syncColorTable(projectSnapshot, forceColorTable);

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
        forceColorTable = true;
    }

    updateSelectionRaycast(renderer, assetSnapshot, projectSnapshot);

    bool needsUpload    = dirty || assetSnapshot.getRevision() != lastRevision || lastRebuildCounter != svoPrefs.getRebuildCounter();
    bool needsTransform = currentStateRev != lastTransformStateRev;
    if (needsUpload || needsTransform)
    {
        std::unique_ptr<BulkViewRAII> view = assetSnapshot.getBulkView();
        if (!view || !view->isType<VoxelAsset8Bit>())
        {
            return;
        }
        const VoxelAsset8Bit& voxelAsset = view->get<VoxelAsset8Bit>();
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

    syncColorTable(projectSnapshot, forceColorTable);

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

void VoxelAsset8BitRenderer::renderSelectionMask(Renderer&, Vulcant::VulcantImage&, const Vulcant::Toolkit::SceneData&) {}
